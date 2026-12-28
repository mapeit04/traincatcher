// =====================================================================
//  config.h – alle Einstellungen an einer Stelle
//  Traincatcher – S-Bahn-Abfahrtsdisplay  (ESP32-2432S028 / CYD2USB)
// =====================================================================
#pragma once

// =====================================================================
//  STANDARDWERTE
//  Alles in diesem Block lässt sich später OHNE Programmieren im
//  WLAN-Portal ändern (Display 3 s gedrückt halten, dann loslassen).
//  Hier stehen nur die Werte, mit denen das Gerät beim ersten Start läuft.
// =====================================================================

// Text auf dem Zug. Ein "♥" wird als rotes Pixel-Herz gezeichnet,
// die Wörter werden automatisch auf die Waggons verteilt ('|' = eigener Waggon).
#define LOVE_TEXT "Ich liebe dich ♥"

// Dauer einer kompletten Durchfahrt (rein + raus) in Millisekunden
#define ANIM_DURATION_MS 6000

// Station: Name (wird beim ersten Abruf über die MVG-Suche aufgelöst)
// oder direkt die globalId. DEFAULT_GLOBAL_ID darf leer sein.
#define DEFAULT_STATION       "Gauting"
#define DEFAULT_GLOBAL_ID     "de:09188:5430"
#define DEFAULT_STATION_NAME  "Gauting"            // Kopfzeile ("" = Name aus der Suche)

// Zwei Richtungen: oben (groß, 3 Züge) und unten (klein, 2 Züge).
// Ein Zug landet UNTEN, wenn sein Ziel ein Wort aus DEFAULT_OUT_DESTS enthält,
// OBEN, wenn es eins aus DEFAULT_IN_DESTS enthält. Sonst entscheidet das Gleis
// (Gleis unten -> unten, alles andere -> oben). Gleis 0 = egal.
#define DEFAULT_DIR_IN_NAME   "München"
#define DEFAULT_DIR_OUT_NAME  "Starnberg / Tutzing"
#define DEFAULT_IN_DESTS      "München, Grafing, Ebersberg, Zorneding, Pasing, Hauptbahnhof, Ostbahnhof, Leuchtenbergring, Kirchseeon, Stockdorf, Planegg, Westkreuz, Marienplatz, Karlsplatz"
#define DEFAULT_OUT_DESTS     "Starnberg, Tutzing, Feldafing, Possenhofen"
#define DEFAULT_PLATFORM_IN   3
#define DEFAULT_PLATFORM_OUT  4

// =====================================================================
//  Datenquelle (inoffizielle MVG-API, wie mvg.de)
// =====================================================================
#define API_HOST_URL      "https://www.mvg.de/api/bgw-pt/v3/departures"
#define API_LOCATIONS_URL "https://www.mvg.de/api/bgw-pt/v3/locations"
#define API_TRANSPORT     "SBAHN"   // SBAHN, UBAHN, TRAM, BUS, BAHN (mehrere mit Komma)
#define API_LIMIT         20        // beide Richtungen zusammen (~10 je Richtung)

#define FETCH_INTERVAL_MS 30000UL           // normale Abfrage alle 30 s
#define RETRY_INTERVAL_MS 15000UL           // nach einem Fehler schneller erneut
#define DATA_STALE_SEC    600               // Daten älter als 10 min -> Warnung

#define ROWS_IN  3                          // Abfahrten oben (groß)
#define ROWS_OUT 2                          // Abfahrten unten (kleiner)

// ---------------------------------------------------------------------
//  WLAN-Einrichtung (WiFiManager Captive Portal)
// ---------------------------------------------------------------------
#define WIFI_AP_NAME       "Traincatcher-Setup" // offenes WLAN zum Einrichten
#define WIFI_PORTAL_TIMEOUT 300             // s, so lange bleibt das Portal offen
#define WIFI_PORTAL_AFTER_MS 120000UL       // ohne WLAN: nach 2 min Portal erneut öffnen
#define SETTINGS_HOLD_MS   3000             // so lange drücken + loslassen = Einstellungen öffnen
#define WIFI_RESET_HOLD_MS 10000            // so lange drücken = alles zurücksetzen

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
