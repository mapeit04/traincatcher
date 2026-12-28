// Abruf der Abfahrten über die (inoffizielle) MVG-API.
// Läuft in einem eigenen FreeRTOS-Task; die Anzeige holt sich mit
// apiGetSnapshot() eine Kopie der Daten (thread-sicher).
#pragma once
#include <Arduino.h>
#include "config.h"

#define MAX_DEPS 16   // beide Richtungen zusammen

struct Departure {
  char     label[6];        // "S6"
  char     dest[40];        // Ziel (UTF-8)
  char     note[64];        // erste Zusatzmeldung, z.B. "Fährt nur bis Zorneding"
  int64_t  plannedSec;      // geplante Abfahrt (Unix-Zeit, s)
  int64_t  realtimeSec;     // prognostizierte Abfahrt (Unix-Zeit, s)
  int16_t  delayMin;        // Verspätung in Minuten
  bool     cancelled;       // Ausfall
  bool     outbound;        // true = stadtauswärts (Starnberg/Tutzing)
  int8_t   platform;        // Gleis (0 = unbekannt)
  uint32_t key;             // eindeutige Kennung (tripCode + geplante Zeit)
};

enum ApiStatus : uint8_t {
  API_STARTING,   // noch keine Daten
  API_OK,         // letzter Abruf erfolgreich
  API_NO_WIFI,    // kein WLAN
  API_ERROR,      // Server-/Netzwerkfehler
};

struct ApiSnapshot {
  Departure deps[MAX_DEPS];
  uint8_t   count;
  char      ticker[320];     // Störungsmeldungen, mit " +++ " verbunden ("" = keine)
  ApiStatus status;
  char      errorText[48];
  time_t    lastSuccess;     // Zeitpunkt des letzten erfolgreichen Abrufs (0 = nie)
  uint32_t  version;         // wird bei jedem erfolgreichen Abruf erhöht
};

void apiBegin();                     // startet den Abruf-Task
void apiGetSnapshot(ApiSnapshot &out);
void apiRequestNow();                // sofort neu abrufen
