// =====================================================================
//  config.h – alle Einstellungen an einer Stelle
//  Abfahrtsdisplay Gauting -> München  (ESP32-2432S028 / CYD2USB)
// =====================================================================
#pragma once

// ---------------------------------------------------------------------
//  Liebesbotschaft auf dem Zug
//  Das "♥" wird automatisch als rotes Pixel-Herz gezeichnet.
//  Die Wörter werden automatisch auf die Waggons verteilt.
// ---------------------------------------------------------------------
#define LOVE_TEXT "Ich liebe dich ♥"   // eigenen Text hier eintragen

// Dauer einer kompletten Durchfahrt (rein + raus) in Millisekunden
#define ANIM_DURATION_MS 6000

// ---------------------------------------------------------------------
//  Station / Datenquelle (inoffizielle MVG-API, wie mvg.de)
// ---------------------------------------------------------------------
#define STATION_GLOBAL_ID "de:09188:5430"   // Gauting (Bahnhof)
#define STATION_NAME      "Gauting"
#define DIR_IN_NAME       "München"              // Block oben (stadteinwärts)
#define DIR_OUT_NAME      "Starnberg / Tutzing"  // Block unten (stadtauswärts)
#define API_HOST_URL      "https://www.mvg.de/api/bgw-pt/v3/departures"
#define API_LIMIT         20                // beide Richtungen zusammen (~10 je Richtung)

// Richtung bestimmen (Teilstring, Groß/Klein egal):
//  - Ziel enthält einen OUTBOUND-Eintrag  -> stadtauswärts (Starnberg/Tutzing)
//  - sonst                                -> Richtung München
// Die API liefert keine Fahrtrichtung, aber das Gleis: Gauting Gleis 3 = München,
// Gleis 4 = Starnberg. Bei Zielen aus keiner der beiden Listen entscheidet das Gleis
// (und es wird im Serial-Log gemeldet).
#define OUTBOUND_DESTS    { "starnberg", "tutzing", "feldafing", "possenhofen" }
#define INBOUND_KNOWN     { "m\xC3\xBCnchen", "grafing", "ebersberg", "zorneding", "pasing", \
                            "hauptbahnhof", "ostbahnhof", "leuchtenbergring", "kirchseeon", \
                            "stockdorf", "planegg", "westkreuz", "marienplatz", "karlsplatz" }
#define PLATFORM_IN       3
#define PLATFORM_OUT      4

#define FETCH_INTERVAL_MS 30000UL           // normale Abfrage alle 30 s
#define RETRY_INTERVAL_MS 15000UL           // nach einem Fehler schneller erneut
#define DATA_STALE_SEC    600               // Daten älter als 10 min -> Warnung

#define ROWS_IN  3                          // Abfahrten Richtung München (groß)
#define ROWS_OUT 2                          // Abfahrten Richtung Starnberg (kleiner)

// ---------------------------------------------------------------------
//  WLAN-Einrichtung (WiFiManager Captive Portal)
// ---------------------------------------------------------------------
#define WIFI_AP_NAME       "S-Bahn-Gauting" // offenes WLAN zum Einrichten
#define WIFI_PORTAL_TIMEOUT 300             // s, so lange bleibt das Portal offen
#define WIFI_PORTAL_AFTER_MS 120000UL       // ohne WLAN: nach 2 min Portal erneut öffnen
#define WIFI_RESET_HOLD_MS 10000            // so lange drücken = alle WLANs vergessen

// ---------------------------------------------------------------------
//  Zeit
// ---------------------------------------------------------------------
#define TZ_INFO     "CET-1CEST,M3.5.0,M10.5.0/3"   // Europe/Berlin inkl. Sommerzeit
#define NTP_SERVER1 "de.pool.ntp.org"
#define NTP_SERVER2 "pool.ntp.org"

// ---------------------------------------------------------------------
//  Nachtmodus
// ---------------------------------------------------------------------
#define NIGHT_START_HOUR    22      // ab 22:00 ...
#define NIGHT_END_HOUR      6       // ... bis 6:00
#define BRIGHTNESS_DAY      255     // 0..255
#define BRIGHTNESS_NIGHT    25
#define ANIMATION_AT_NIGHT  false   // echte Abfahrten nachts animieren?

// ---------------------------------------------------------------------
//  Test / Debug
// ---------------------------------------------------------------------
#define TOUCH_TEST_MODE          1  // Tippen (unterhalb der Kopfzeile) startet Animation
                                    // (abwechselnd Richtung München / Starnberg)
#define TEST_ANIMATION_ON_BOOT   0  // 1 = Animation direkt nach dem Start
#define SHOW_COLOR_TEST_ON_BOOT  0  // kurzer Farbtest beim Start (ROT/GRÜN/BLAU)

// ---------------------------------------------------------------------
//  Hardware (CYD2USB)
// ---------------------------------------------------------------------
#define SCREEN_ROTATION 1           // Querformat; 3 = um 180° gedreht
#define PIN_BACKLIGHT   21
#define PIN_LED_R       4           // RGB-LED auf der Rückseite (aktiv LOW)
#define PIN_LED_G       16
#define PIN_LED_B       17

// Touch XPT2046 (eigener SPI-Bus)
#define TOUCH_CS   33
#define TOUCH_IRQ  36
#define TOUCH_MOSI 32
#define TOUCH_MISO 39
#define TOUCH_CLK  25
// Rohwerte -> Pixel (bei Bedarf anhand der Serial-Ausgabe "Touch raw" anpassen)
#define TOUCH_X_MIN 300
#define TOUCH_X_MAX 3800
#define TOUCH_Y_MIN 300
#define TOUCH_Y_MAX 3800
#define TOUCH_ROTATION 1
