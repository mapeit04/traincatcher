// Einstellungen, die man ohne Programmieren im WLAN-Portal ändern kann
// (Station, Richtungen, Text auf dem Zug). Dauerhaft im Flash (NVS) gespeichert,
// Standardwerte kommen aus config.h.
#pragma once
#include <Arduino.h>

#define SET_MAX_TOK 12

struct Settings {
  char station[48];       // Eingabe im Portal: Stationsname ("Pasing") oder globalId ("de:09162:10")
  char globalId[24];      // aufgelöste MVG-globalId ("" = muss noch gesucht werden)
  char stationName[32];   // Anzeige in der Kopfzeile ("" = Name aus der Suche)
  char dirIn[32];         // Überschrift oberer Block
  char dirOut[32];        // Überschrift unterer Block
  char inDests[200];      // Ziele für oben, kommagetrennt
  char outDests[200];     // Ziele für unten, kommagetrennt
  int  platformIn;        // Gleis oben (0 = egal)
  int  platformOut;       // Gleis unten (0 = egal)
  char text[100];         // Text auf dem Zug

  // abgeleitet (klein geschrieben, aus inDests/outDests)
  char inTok[SET_MAX_TOK][28];
  uint8_t nIn;
  char outTok[SET_MAX_TOK][28];
  uint8_t nOut;
};

extern Settings cfg;

void settingsLoad();            // aus dem Flash laden (fehlende Werte = Standard)
void settingsSave();            // in den Flash schreiben
void settingsReset();           // alles auf Standard zurück (und speichern)
void settingsParseLists();      // inTok/outTok neu berechnen
void settingsPrint();           // ins Serial-Log

// Kleinbuchstaben (ASCII + deutsche Umlaute in UTF-8: Ä/Ö/Ü -> ä/ö/ü)
void lowerDE(const char *in, char *out, size_t n);
