#include "wifilist.h"
#include <WiFi.h>
#include <Preferences.h>
#include <esp_wifi.h>

static const char *NS = "wifilist";

struct Entry { String ssid, pass; };

static int load(Entry *e) {
  Preferences p;
  p.begin(NS, true);
  int n = min((int)p.getUChar("n", 0), WIFI_LIST_MAX);
  for (int i = 0; i < n; i++) {
    char k[4];
    snprintf(k, sizeof(k), "s%d", i);
    e[i].ssid = p.getString(k, "");
    snprintf(k, sizeof(k), "p%d", i);
    e[i].pass = p.getString(k, "");
  }
  p.end();
  return n;
}

static void save(const Entry *e, int n) {
  Preferences p;
  p.begin(NS, false);
  p.clear();
  p.putUChar("n", n);
  for (int i = 0; i < n; i++) {
    char k[4];
    snprintf(k, sizeof(k), "s%d", i);
    p.putString(k, e[i].ssid);
    snprintf(k, sizeof(k), "p%d", i);
    p.putString(k, e[i].pass);
  }
  p.end();
}

void wifiListAdd(const char *ssid, const char *pass) {
  if (!ssid || !ssid[0]) return;
  Entry e[WIFI_LIST_MAX + 1];
  int n = load(e);
  Entry out[WIFI_LIST_MAX];
  int m = 0;
  out[m++] = {String(ssid), String(pass ? pass : "")};   // neu/aktualisiert nach vorne
  for (int i = 0; i < n && m < WIFI_LIST_MAX; i++)
    if (e[i].ssid != ssid) out[m++] = e[i];
  save(out, m);
  Serial.printf("[WIFI] Gespeichert: '%s' (%d WLAN(s) in der Liste)\n", ssid, m);
}

void wifiListClear() {
  Preferences p;
  p.begin(NS, false);
  p.clear();
  p.end();
}

int wifiListCount() {
  Entry e[WIFI_LIST_MAX];
  return load(e);
}

void wifiListPrint() {
  Entry e[WIFI_LIST_MAX];
  int n = load(e);
  Serial.printf("[WIFI] Bekannte WLANs (%d):\n", n);
  for (int i = 0; i < n; i++) Serial.printf("       %d. '%s'\n", i + 1, e[i].ssid.c_str());
}

void wifiListImportLegacy() {
  if (wifiListCount() > 0) return;
  wifi_config_t conf;
  if (esp_wifi_get_config(WIFI_IF_STA, &conf) != ESP_OK) return;
  const char *ssid = (const char *)conf.sta.ssid;
  if (!ssid[0]) return;
  char s[33], pw[65];
  strlcpy(s, ssid, sizeof(s));
  strlcpy(pw, (const char *)conf.sta.password, sizeof(pw));
  Serial.printf("[WIFI] Uebernehme bisher gespeichertes WLAN '%s' in die Liste\n", s);
  wifiListAdd(s, pw);
}

bool wifiConnectKnown(uint32_t timeoutMs) {
  Entry e[WIFI_LIST_MAX];
  int n = load(e);
  if (n == 0) { Serial.println("[WIFI] Keine WLANs gespeichert"); return false; }

  // Umgebung scannen und das stärkste bekannte WLAN wählen
  int found = WiFi.scanNetworks();
  int best = -1, bestRssi = -1000;
  for (int j = 0; j < found; j++) {
    String s = WiFi.SSID(j);
    for (int i = 0; i < n; i++)
      if (s == e[i].ssid && WiFi.RSSI(j) > bestRssi) { best = i; bestRssi = WiFi.RSSI(j); }
  }
  WiFi.scanDelete();
  if (best < 0) {
    Serial.printf("[WIFI] Kein bekanntes WLAN in Reichweite (%d Netze gefunden)\n", found);
    return false;
  }

  Serial.printf("[WIFI] Verbinde mit '%s' (RSSI %d) ...\n", e[best].ssid.c_str(), bestRssi);
  WiFi.begin(e[best].ssid.c_str(), e[best].pass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) delay(200);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("[WIFI] Verbindung mit '%s' fehlgeschlagen (Passwort falsch?)\n",
                  e[best].ssid.c_str());
    WiFi.disconnect();
    return false;
  }
  Serial.printf("[WIFI] verbunden: %s, IP %s, RSSI %d\n", WiFi.SSID().c_str(),
                WiFi.localIP().toString().c_str(), WiFi.RSSI());
  return true;
}
