// Textausgabe mit deutschen Umlauten und Pixel-Herz.
// Die FreeFonts von TFT_eSPI enthalten nur ASCII – Umlaute werden deshalb
// als Grundbuchstabe + zwei gezeichnete Punkte dargestellt, "ß" als "ss",
// und "♥" als rotes Pixel-Herz.
#pragma once
#include <TFT_eSPI.h>

// Zeichnet ein Pixel-Herz (9x8 Raster) mit Skalierung `scale`, oben links bei x,y
void drawPixelHeart(TFT_eSPI &g, int x, int y, int scale, uint16_t color);
inline int pixelHeartW(int scale) { return 9 * scale; }
inline int pixelHeartH(int scale) { return 8 * scale; }

// Breite eines UTF-8-Textes im angegebenen Font
int textWidthDE(TFT_eSPI &g, const GFXfont *font, const char *utf8);

// Zeichnet UTF-8-Text; (x, baseline) = linker Rand und Grundlinie.
// Gibt die x-Position hinter dem Text zurück.
int drawTextDE(TFT_eSPI &g, const GFXfont *font, const char *utf8, int x, int baseline,
               uint16_t color, uint16_t heartColor = 0xF800);

// Höhe der Großbuchstaben (Pixel über der Grundlinie)
int capHeight(const GFXfont *font);

// Kürzt einen Text (in-place, UTF-8 sicher) mit "..." auf maxW Pixel
void fitTextDE(TFT_eSPI &g, const GFXfont *font, char *utf8, int maxW);
