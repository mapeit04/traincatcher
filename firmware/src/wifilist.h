// Liste bekannter WLANs (bis zu WIFI_LIST_MAX), dauerhaft im Flash (NVS) gespeichert.
// Beim Verbinden wird das stärkste bekannte WLAN in Reichweite gewählt.
#pragma once
#include <Arduino.h>

#define WIFI_LIST_MAX 5

// Fügt ein WLAN hinzu (oder aktualisiert das Passwort). Neuestes steht vorne;
// ist die Liste voll, fällt das älteste heraus.
void wifiListAdd(const char *ssid, const char *pass);
void wifiListClear();
int  wifiListCount();
void wifiListPrint();                 // SSIDs ins Serial-Log (ohne Passwörter)

// Übernimmt einmalig ein vom ESP selbst gespeichertes WLAN (ältere Firmware) in die Liste
void wifiListImportLegacy();

// Sucht bekannte WLANs in Reichweite und verbindet mit dem stärksten.
// true = verbunden.
bool wifiConnectKnown(uint32_t timeoutMs);
