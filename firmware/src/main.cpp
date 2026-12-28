// =====================================================================
//  Traincatcher – S-Bahn-Abfahrtsdisplay Gauting -> München
//  ESP32-2432S028 (CYD2USB), TFT_eSPI, MVG-API
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "config.h"
#include "api.h"
#include "display.h"
#include "animation.h"
#include "wifilist.h"

static SPIClass touchSpi(VSPI);
static XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);

static ApiSnapshot snap;          // aktuelle Kopie der Daten
static ApiSnapshot prevSnap;      // vorherige Kopie (zum Erkennen verschwundener Züge)
static View view = VIEW_LIST;
static time_t lastNow = 0;
static bool lastNight = false;

// Bereits animierte Züge merken (damit jede Abfahrt nur einmal animiert wird)
static uint32_t animatedKeys[12];
static uint8_t animatedPos = 0;
static bool wasAnimated(uint32_t k) {
  for (uint32_t a : animatedKeys) if (a == k) return true;
  return false;
}
static void markAnimated(uint32_t k) {
  animatedKeys[animatedPos] = k;
  animatedPos = (animatedPos + 1) % 12;
}

static bool timeValid(time_t t) { return t > 1700000000; }

static bool isNight(time_t now) {
  if (!timeValid(now)) return false;
  struct tm tm;
  localtime_r(&now, &tm);
  if (NIGHT_START_HOUR > NIGHT_END_HOUR)
    return tm.tm_hour >= NIGHT_START_HOUR || tm.tm_hour < NIGHT_END_HOUR;
  return tm.tm_hour >= NIGHT_START_HOUR && tm.tm_hour < NIGHT_END_HOUR;
}

// Animation abspielen, danach Normalansicht komplett neu zeichnen
// leftToRight = true: Richtung München, false: Richtung Starnberg
static void playAnimation(const char *caption, bool leftToRight) {
  time_t now = time(nullptr);
  animationRun(displayTft(), caption, isNight(now), leftToRight);
  displayInvalidate();
  displayDrawMain(snap, time(nullptr), view, WiFi.status() == WL_CONNECTED);
  displayFooter(snap, time(nullptr), WiFi.status() == WL_CONNECTED);
}

static void animateDeparture(const Departure &d) {
  markAnimated(d.key);
  time_t now = time(nullptr);
  if (isNight(now) && !ANIMATION_AT_NIGHT) {
    Serial.printf("[MAIN] Abfahrt %s (Nacht, keine Animation)\n", d.dest);
    return;
  }
  char cap[80];
  snprintf(cap, sizeof(cap), "%s nach %s f\xC3\xA4hrt ab", d.label, d.dest);
  Serial.printf("[MAIN] Abfahrt erkannt: %s\n", cap);
  playAnimation(cap, !d.outbound);
}

// Prüft, ob gerade ein Zug abgefahren ist
static void checkDepartures(time_t now) {
  if (!timeValid(now)) return;
  if (!timeValid(lastNow)) { lastNow = now; return; }
  // 1) Abfahrtszeit wurde gerade überschritten (Countdown erreicht 0 -> weg)
  for (int i = 0; i < snap.count; i++) {
    const Departure &d = snap.deps[i];
    if (d.cancelled || wasAnimated(d.key)) continue;
    if (d.realtimeSec > lastNow && d.realtimeSec <= now) {
      lastNow = now;
      animateDeparture(d);
      return;   // höchstens eine Animation pro Durchlauf
    }
  }
  lastNow = now;
}

// 2) Nach neuem Abruf: Zug ist aus der Liste verschwunden, obwohl er kurz bevorstand
static void checkVanished(time_t now) {
  for (int i = 0; i < prevSnap.count; i++) {
    const Departure &o = prevSnap.deps[i];
    if (o.cancelled || wasAnimated(o.key)) continue;
    long left = (long)(o.realtimeSec - now);
    if (left > 90 || left < -120) continue;
    bool still = false;
    for (int j = 0; j < snap.count; j++) if (snap.deps[j].key == o.key) still = true;
    if (!still) { animateDeparture(o); return; }
  }
}

// ---------------------------------------------------------------------
// Touch: Kopfzeile = Ansicht wechseln, Rest = Animations-Test,
//        lange halten (10 s) = WLAN-Daten löschen
static void handleTouch() {
  static bool wasDown = false;
  static uint32_t downSince = 0;
  static int downX = 0, downY = 0;
  static bool resetShown = false;

  bool down = ts.touched();
  uint32_t ms = millis();
  if (down) {
    TS_Point p = ts.getPoint();
    if (p.z < 200) down = false;   // zu schwacher Druck
    else if (!wasDown) {
      downSince = ms;
      downX = constrain(map(p.x, TOUCH_X_MIN, TOUCH_X_MAX, 0, SCR_W), 0, SCR_W - 1);
      downY = constrain(map(p.y, TOUCH_Y_MIN, TOUCH_Y_MAX, 0, SCR_H), 0, SCR_H - 1);
      Serial.printf("[TOUCH] raw x=%d y=%d z=%d -> %d,%d\n", p.x, p.y, p.z, downX, downY);
    }
  }
  if (down) {
    if (ms - downSince > 3000 && !resetShown) {
      displayMessage("WLAN zur\xC3\xBC" "cksetzen?", "Weiter gedr\xC3\xBC" "ckt halten ...",
                     "", "", C_WARN);
      resetShown = true;
    }
    if (ms - downSince > WIFI_RESET_HOLD_MS) {
      displayMessage("WLAN gel\xC3\xB6scht", "Neustart ...", "", "", C_WARN);
      wifiListClear();          // alle gespeicherten WLANs vergessen
      WiFiManager wm;
      wm.resetSettings();
      delay(1500);
      ESP.restart();
    }
  } else if (wasDown) {   // losgelassen
    uint32_t held = ms - downSince;
    if (resetShown) {   // abgebrochen -> normale Anzeige
      resetShown = false;
      displayInvalidate();
    } else if (held < 1500) {
      if (downY < HEADER_H + 10) {
        view = (view == VIEW_LIST) ? VIEW_BIG : VIEW_LIST;
        Serial.printf("[TOUCH] Ansicht: %s\n", view == VIEW_LIST ? "Liste" : "Gross");
      } else if (TOUCH_TEST_MODE) {
        static bool testDir = true;   // abwechselnd beide Richtungen
        Serial.printf("[TOUCH] Test-Animation %s\n", testDir ? "Ri. Muenchen" : "Ri. Starnberg");
        playAnimation(testDir ? "Testfahrt nach M\xC3\xBCnchen \xE2\x99\xA5"
                              : "Testfahrt nach Starnberg \xE2\x99\xA5", testDir);
        testDir = !testDir;
      }
    }
  }
  wasDown = down;
}

// ---------------------------------------------------------------------
// WLAN über USB hinzufügen (zum Einrichten am PC, ohne Zugangsdaten im Code):
// In den ersten Sekunden nach dem Start die Zeile
//   WIFI <SSID><TAB><Passwort>
// senden. Das WLAN kommt in die Liste bekannter WLANs (dauerhaft im Flash).
static void serialWifiWindow(uint32_t ms) {
  Serial.println("[WIFI] USB-Einrichtung moeglich: 'WIFI <ssid>\\t<passwort>'");
  String line;
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\r') continue;
      if (c != '\n') { if (line.length() < 200) line += c; continue; }
      int tab = line.indexOf('\t');
      if (line.startsWith("WIFI ") && tab > 5) {
        wifiListAdd(line.substring(5, tab).c_str(), line.substring(tab + 1).c_str());
        t0 = millis();   // Fenster verlängern, damit mehrere WLANs gesendet werden können
      }
      line = "";
    }
    delay(10);
  }
}

// Einrichtungs-Portal (offenes WLAN "S-Bahn-Gauting"). Blockiert max. WIFI_PORTAL_TIMEOUT.
// Ein dort eingetragenes WLAN wird zur Liste hinzugefügt.
static bool runPortal() {
  WiFiManager wm;
  wm.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT);
  wm.setConnectTimeout(20);
  wm.setTitle("S-Bahn Gauting");
  wm.setAPCallback([](WiFiManager *) {
    Serial.println("[WIFI] Einrichtungs-Portal aktiv");
    displayMessage("WLAN einrichten", "Mit dem WLAN verbinden:", "\"" WIFI_AP_NAME "\"",
                   "dann Netz w\xC3\xA4hlen + Passwort", C_NOW);
  });
  bool ok = wm.startConfigPortal(WIFI_AP_NAME);
  if (ok) {
    wifiListAdd(WiFi.SSID().c_str(), WiFi.psk().c_str());
    Serial.printf("[WIFI] verbunden: %s, IP %s\n", WiFi.SSID().c_str(),
                  WiFi.localIP().toString().c_str());
  } else {
    Serial.println("[WIFI] Portal-Timeout - versuche weiter bekannte WLANs");
  }
  WiFi.mode(WIFI_STA);
  displayInvalidate();
  return ok;
}

static void setupWifi() {
  WiFi.mode(WIFI_STA);
  wifiListPrint();
  displayMessage("Starte ...", "Suche bekanntes WLAN", "", "");
  // zwei Versuche, dann Einrichtungs-Portal
  if (wifiConnectKnown(20000) || wifiConnectKnown(20000)) {
    WiFi.setAutoReconnect(true);
    return;
  }
  runPortal();
  WiFi.setAutoReconnect(true);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== Abfahrtsdisplay Gauting -> Muenchen ===");

  // RGB-LED auf der Rückseite aus (aktiv LOW)
  for (int pin : {PIN_LED_R, PIN_LED_G, PIN_LED_B}) { pinMode(pin, OUTPUT); digitalWrite(pin, HIGH); }

  displayBegin();
  touchSpi.begin(TOUCH_CLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  ts.begin(touchSpi);
  ts.setRotation(TOUCH_ROTATION);

#if SHOW_COLOR_TEST_ON_BOOT
  displayColorTest();
#else
  displayMessage("Starte ...", "", "", "");
#endif
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);   // WLANs verwaltet unsere eigene Liste
  wifiListImportLegacy();   // vor dem USB-Fenster: bisher gespeichertes WLAN übernehmen
  serialWifiWindow(2500);   // 2,5 s auf USB-Befehle hören (Farbtest bleibt so lange sichtbar)

  setupWifi();
  configTzTime(TZ_INFO, NTP_SERVER1, NTP_SERVER2);
  apiBegin();

  memset(&snap, 0, sizeof(snap));
  memset(&prevSnap, 0, sizeof(prevSnap));
  displayInvalidate();

#if TEST_ANIMATION_ON_BOOT
  playAnimation("Testfahrt \xE2\x99\xA5", true);
  playAnimation("Testfahrt \xE2\x99\xA5", false);
#endif
}

void loop() {
  static uint32_t lastDraw = 0, lastHeapLog = 0, lastWifiKick = 0;
  static uint32_t lastVersion = 0;
  static time_t lastSec = 0;
  uint32_t ms = millis();

  handleTouch();

  // Test per USB: "ANIM M" (Ri. München) / "ANIM S" (Ri. Starnberg)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.startsWith("ANIM")) {
      bool toMunich = !cmd.endsWith("S");
      playAnimation(toMunich ? "Testfahrt nach M\xC3\xBCnchen \xE2\x99\xA5"
                             : "Testfahrt nach Starnberg \xE2\x99\xA5", toMunich);
    }
  }

  // Neue Daten vom API-Task übernehmen
  ApiSnapshot &fresh = prevSnap;   // prevSnap als Puffer nutzen und dann tauschen
  static ApiSnapshot tmp;
  apiGetSnapshot(tmp);
  bool newData = tmp.version != lastVersion;
  if (newData) {
    memcpy(&fresh, &snap, sizeof(ApiSnapshot));   // alte Daten merken
    memcpy(&snap, &tmp, sizeof(ApiSnapshot));
    lastVersion = tmp.version;
  } else {
    // Status/Fehlertext aktualisieren, Daten behalten
    snap.status = tmp.status;
    memcpy(snap.errorText, tmp.errorText, sizeof(snap.errorText));
  }

  time_t now = time(nullptr);
  bool wifiOk = WiFi.status() == WL_CONNECTED;

  if (newData && timeValid(now)) checkVanished(now);
  checkDepartures(now);

  // Hauptanzeige 1x pro Sekunde bzw. bei Änderungen
  static View lastView = VIEW_LIST;
  if (now != lastSec || newData || view != lastView || ms - lastDraw > 1000) {
    displayDrawMain(snap, now, view, wifiOk);
    lastSec = now;
    lastView = view;
    lastDraw = ms;
  }
  displayFooter(snap, now, wifiOk);

  // Nachtmodus: Helligkeit
  bool night = isNight(now);
  if (night != lastNight || ms < 2000) {
    displaySetBrightness(night ? BRIGHTNESS_NIGHT : BRIGHTNESS_DAY);
    if (night != lastNight) Serial.printf("[MAIN] %s\n", night ? "Nachtmodus" : "Tagmodus");
    lastNight = night;
  }

  // WLAN weg? Alle 30 s bekannte WLANs suchen; nach WIFI_PORTAL_AFTER_MS ohne
  // Verbindung das Einrichtungs-Portal öffnen (wiederholt sich, bis es klappt)
  static uint32_t offlineSince = 0;
  if (wifiOk) {
    offlineSince = 0;
  } else {
    if (!offlineSince) offlineSince = ms;
    if (ms - lastWifiKick > 30000) {
      lastWifiKick = ms;
      Serial.println("[WIFI] nicht verbunden - suche bekannte WLANs");
      wifiConnectKnown(15000);
    }
    if (WiFi.status() != WL_CONNECTED && millis() - offlineSince > WIFI_PORTAL_AFTER_MS) {
      runPortal();
      offlineSince = lastWifiKick = millis();
    }
  }

  if (ms - lastHeapLog > 60000) {
    lastHeapLog = ms;
    Serial.printf("[MAIN] Heap frei %u, max Block %u, min jemals %u\n", ESP.getFreeHeap(),
                  ESP.getMaxAllocHeap(), ESP.getMinFreeHeap());
  }
  delay(5);
}
