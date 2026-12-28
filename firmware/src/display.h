// Anzeige: Kopfzeile, Abfahrtsliste / Großansicht, Laufband
#pragma once
#include <TFT_eSPI.h>
#include "api.h"

enum View : uint8_t { VIEW_LIST, VIEW_BIG };

// Farben (RGB565)
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}
constexpr uint16_t C_BG      = rgb(8, 14, 30);
constexpr uint16_t C_HEADER  = rgb(0, 51, 102);    // MVV-Blau
constexpr uint16_t C_SBAHN   = rgb(64, 131, 53);   // MVV S-Bahn-Grün
constexpr uint16_t C_TEXT    = TFT_WHITE;
constexpr uint16_t C_DIM     = rgb(150, 160, 178);
constexpr uint16_t C_LINE    = rgb(40, 50, 72);
constexpr uint16_t C_DELAY   = rgb(255, 70, 60);
constexpr uint16_t C_NOW     = rgb(255, 210, 0);
constexpr uint16_t C_WARN    = rgb(255, 190, 0);

constexpr uint16_t C_SUBHDR  = rgb(30, 44, 72);   // Block-Überschriften

// Layout (Querformat 320x240)
//   0.. 36  Kopfzeile "Gauting" + Uhr
//  36.. 52  Überschrift "→ München  Gleis 3"
//  52..163  3 große Zeilen (je 37 px)
// 163..179  Überschrift "→ Starnberg / Tutzing  Gleis 4"
// 179..215  2 kleine Zeilen (je 18 px)
// 216..240  Laufband / Status
constexpr int SCR_W = 320, SCR_H = 240;
constexpr int HEADER_H = 36;
constexpr int SUB_H = 16;
constexpr int ROW_IN_H = 37;
constexpr int ROW_OUT_H = 18;
constexpr int Y_SUB_IN = HEADER_H;
constexpr int Y_ROWS_IN = Y_SUB_IN + SUB_H;
constexpr int Y_SUB_OUT = Y_ROWS_IN + ROWS_IN * ROW_IN_H;
constexpr int Y_ROWS_OUT = Y_SUB_OUT + SUB_H;
constexpr int FOOTER_Y = 216;
constexpr int FOOTER_H = SCR_H - FOOTER_Y;              // 24
static_assert(Y_ROWS_OUT + ROWS_OUT * ROW_OUT_H <= FOOTER_Y, "Layout passt nicht");

void displayBegin();
TFT_eSPI &displayTft();
void displaySetBrightness(uint8_t level);
void displayColorTest();
// Vollbild-Hinweis (z.B. WLAN-Einrichtung); Zeilen dürfen leer ("") sein
void displayMessage(const char *title, const char *l1, const char *l2, const char *l3,
                    uint16_t titleColor = C_TEXT);
// Hauptanzeige (Kopf + Liste/Großansicht); ca. 1x pro Sekunde aufrufen
void displayDrawMain(const ApiSnapshot &snap, time_t now, View view, bool wifiOk);
// Laufband/Statuszeile unten; möglichst oft aufrufen (bewegt sich zeitbasiert)
void displayFooter(const ApiSnapshot &snap, time_t now, bool wifiOk);
// Footer komplett neu zeichnen (z.B. nach der Animation)
void displayInvalidate();
