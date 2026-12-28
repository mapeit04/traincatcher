#include "api.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

static ApiSnapshot      g_shared;        // geteilte Daten (geschützt durch Mutex)
static SemaphoreHandle_t g_mutex = nullptr;
static TaskHandle_t      g_task = nullptr;

static const char *const OUT_DESTS[] = OUTBOUND_DESTS;
static const char *const IN_KNOWN[] = INBOUND_KNOWN;

// Kleinbuchstaben (ASCII + deutsche Umlaute in UTF-8: Ä/Ö/Ü -> ä/ö/ü)
static void toLowerDE(const char *in, char *out, size_t n) {
  size_t i = 0;
  for (; in[i] && i < n - 1; i++) {
    uint8_t c = in[i];
    if (i > 0 && (uint8_t)in[i - 1] == 0xC3 && c >= 0x80 && c <= 0x9E) c += 0x20;
    else c = tolower(c);
    out[i] = (char)c;
  }
  out[i] = 0;
}

static bool containsAny(const char *lower, const char *const *list, size_t n) {
  for (size_t i = 0; i < n; i++)
    if (strstr(lower, list[i])) return true;
  return false;
}

// Unbekannte Ziele nur einmal melden (kleiner Hash-Speicher)
static uint32_t loggedHashes[16];
static uint8_t loggedPos = 0;
static bool firstLog(const char *s) {
  uint32_t h = 2166136261u;
  while (*s) h = (h ^ (uint8_t)*s++) * 16777619u;
  for (uint32_t x : loggedHashes) if (x == h) return false;
  loggedHashes[loggedPos] = h;
  loggedPos = (loggedPos + 1) % 16;
  return true;
}

// Richtung bestimmen: true = stadtauswärts (Starnberg/Tutzing)
static bool classifyOutbound(const char *dest, int platform) {
  char lower[48];
  toLowerDE(dest, lower, sizeof(lower));
  bool out = containsAny(lower, OUT_DESTS, sizeof(OUT_DESTS) / sizeof(OUT_DESTS[0]));
  bool inKnown = containsAny(lower, IN_KNOWN, sizeof(IN_KNOWN) / sizeof(IN_KNOWN[0]));
  if (out) {
    if (platform == PLATFORM_IN && firstLog(dest))
      Serial.printf("[API] Hinweis: '%s' (stadtauswaerts) faehrt von Gleis %d\n", dest, platform);
    return true;
  }
  if (inKnown) {
    if (platform == PLATFORM_OUT && firstLog(dest))
      Serial.printf("[API] Hinweis: '%s' (Ri. Muenchen) faehrt von Gleis %d\n", dest, platform);
    return false;
  }
  // Unbekanntes Ziel: Gleis entscheidet, sonst Richtung München
  bool res = (platform == PLATFORM_OUT);
  if (firstLog(dest))
    Serial.printf("[API] UNBEKANNTES Ziel: '%s' (Gleis %d) -> eingeordnet als %s\n", dest,
                  platform, res ? "stadtauswaerts" : "Richtung Muenchen");
  return res;
}

static void setError(ApiStatus st, const char *txt) {
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  g_shared.status = st;
  strlcpy(g_shared.errorText, txt, sizeof(g_shared.errorText));
  xSemaphoreGive(g_mutex);
}

// Ein Abruf. Gibt true bei Erfolg zurück.
static bool fetchOnce() {
  if (WiFi.status() != WL_CONNECTED) {
    setError(API_NO_WIFI, "Kein WLAN");
    return false;
  }

  WiFiClientSecure client;
  // Hinweis: Zertifikat wird nicht geprüft (MVG-Zertifikate wechseln regelmäßig,
  // es werden nur öffentliche Fahrplandaten gelesen).
  client.setInsecure();
  client.setTimeout(10);

  HTTPClient http;
  String url = String(API_HOST_URL) + "?globalId=" + STATION_GLOBAL_ID +
               "&limit=" + API_LIMIT + "&transportTypes=SBAHN";
  http.useHTTP10(true);            // kein Chunked-Encoding -> direkt streamen
  http.setTimeout(10000);
  http.setUserAgent("Mozilla/5.0 (ESP32 Abfahrtsdisplay)");
  if (!http.begin(client, url)) {
    setError(API_ERROR, "Verbindung fehlgeschlagen");
    return false;
  }
  int code = http.GET();
  if (code != 200) {
    char buf[48];
    if (code < 0) snprintf(buf, sizeof(buf), "Netzwerkfehler (%d)", code);
    else snprintf(buf, sizeof(buf), "MVG-Server: HTTP %d", code);
    Serial.printf("[API] %s\n", buf);
    http.end();
    setError(API_ERROR, buf);
    return false;
  }

  // Filter: nur die Felder parsen, die wir brauchen (spart viel RAM)
  JsonDocument filter;
  JsonObject f = filter[0].to<JsonObject>();
  f["plannedDepartureTime"] = true;
  f["realtimeDepartureTime"] = true;
  f["delayInMinutes"] = true;
  f["cancelled"] = true;
  f["label"] = true;
  f["destination"] = true;
  f["tripCode"] = true;
  f["platform"] = true;
  f["messages"] = true;
  f["infos"][0]["message"] = true;
  f["infos"][0]["type"] = true;

  JsonDocument doc;
  DeserializationError err =
      deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
  http.end();
  if (err) {
    Serial.printf("[API] JSON-Fehler: %s\n", err.c_str());
    setError(API_ERROR, "Antwort unlesbar");
    return false;
  }

  // In lokale Struktur übernehmen
  static ApiSnapshot tmp;   // static: nicht auf dem Task-Stack
  tmp.count = 0;
  tmp.ticker[0] = 0;
  for (JsonObject d : doc.as<JsonArray>()) {
    // Störungsmeldungen (INCIDENT) aller Züge einsammeln – auch Gegenrichtung,
    // denn die betreffen meist die ganze Strecke
    for (JsonObject inf : d["infos"].as<JsonArray>()) {
      const char *type = inf["type"] | "";
      const char *msg = inf["message"] | "";
      if (strcmp(type, "INCIDENT") != 0 || !msg[0]) continue;
      if (strstr(tmp.ticker, msg)) continue;  // doppelt
      if (strlen(tmp.ticker) + strlen(msg) + 8 >= sizeof(tmp.ticker)) continue;
      if (tmp.ticker[0]) strlcat(tmp.ticker, "   +++   ", sizeof(tmp.ticker));
      strlcat(tmp.ticker, msg, sizeof(tmp.ticker));
    }

    const char *label = d["label"] | "";
    const char *dest = d["destination"] | "";
    if (label[0] != 'S') continue;          // nur S-Bahn
    if (tmp.count >= MAX_DEPS) continue;
    int platform = d["platform"] | 0;

    Departure &dep = tmp.deps[tmp.count++];
    dep.platform = (int8_t)platform;
    dep.outbound = classifyOutbound(dest, platform);
    strlcpy(dep.label, label, sizeof(dep.label));
    strlcpy(dep.dest, dest, sizeof(dep.dest));
    const char *note = d["messages"][0] | "";
    strlcpy(dep.note, note, sizeof(dep.note));
    dep.plannedSec = (d["plannedDepartureTime"] | (int64_t)0) / 1000;
    dep.realtimeSec = (d["realtimeDepartureTime"] | (int64_t)0) / 1000;
    if (dep.realtimeSec == 0) dep.realtimeSec = dep.plannedSec;
    dep.delayMin = d["delayInMinutes"] | 0;
    dep.cancelled = d["cancelled"] | false;
    uint32_t trip = d["tripCode"] | 0;
    dep.key = trip * 2654435761u ^ (uint32_t)dep.plannedSec;
  }

  tmp.status = API_OK;
  tmp.errorText[0] = 0;
  tmp.lastSuccess = time(nullptr);

  xSemaphoreTake(g_mutex, portMAX_DELAY);
  tmp.version = g_shared.version + 1;
  memcpy(&g_shared, &tmp, sizeof(ApiSnapshot));
  xSemaphoreGive(g_mutex);

  int nOut = 0;
  for (int i = 0; i < tmp.count; i++) nOut += tmp.deps[i].outbound;
  Serial.printf("[API] OK: %u Abfahrten (%d Ri. Muenchen, %d Ri. Starnberg), Heap frei %u "
                "(max Block %u)\n",
                tmp.count, tmp.count - nOut, nOut, ESP.getFreeHeap(), ESP.getMaxAllocHeap());
  for (int i = 0; i < tmp.count; i++) {
    const Departure &d = tmp.deps[i];
    struct tm t;
    time_t rt = (time_t)d.realtimeSec;
    localtime_r(&rt, &t);
    Serial.printf("      %s %-3s Gl.%d %-20s %02d:%02d %+d%s %s\n", d.outbound ? "<-" : "->",
                  d.label, d.platform, d.dest, t.tm_hour, t.tm_min, d.delayMin,
                  d.cancelled ? " AUSFALL" : "", d.note);
  }
  if (tmp.ticker[0]) Serial.printf("      Stoerung: %s\n", tmp.ticker);
  return true;
}

static void apiTask(void *) {
  for (;;) {
    bool ok = fetchOnce();
    // Warten bis zum nächsten Abruf – oder bis apiRequestNow() weckt
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(ok ? FETCH_INTERVAL_MS : RETRY_INTERVAL_MS));
  }
}

void apiBegin() {
  memset(&g_shared, 0, sizeof(g_shared));
  g_shared.status = API_STARTING;
  g_mutex = xSemaphoreCreateMutex();
  // Core 0 (dort läuft auch WLAN), Anzeige bleibt auf Core 1 flüssig
  xTaskCreatePinnedToCore(apiTask, "api", 12288, nullptr, 1, &g_task, 0);
}

void apiGetSnapshot(ApiSnapshot &out) {
  xSemaphoreTake(g_mutex, portMAX_DELAY);
  memcpy(&out, &g_shared, sizeof(ApiSnapshot));
  xSemaphoreGive(g_mutex);
}

void apiRequestNow() {
  if (g_task) xTaskNotifyGive(g_task);
}
