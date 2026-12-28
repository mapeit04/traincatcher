#include "textutil.h"

// 9x8 Pixel-Herz
static const uint16_t HEART[8] = {
    0b011000110,
    0b111101111,
    0b111111111,
    0b111111111,
    0b011111110,
    0b001111100,
    0b000111000,
    0b000010000,
};

void drawPixelHeart(TFT_eSPI &g, int x, int y, int scale, uint16_t color) {
  for (int r = 0; r < 8; r++)
    for (int c = 0; c < 9; c++)
      if (HEART[r] & (1 << (8 - c))) g.fillRect(x + c * scale, y + r * scale, scale, scale, color);
  // kleiner Glanzpunkt
  if (scale >= 2) g.fillRect(x + 2 * scale, y + 1 * scale, scale, scale, TFT_WHITE);
}

// ---------------------------------------------------------------------
// Ein "Zeichen" nach dem Dekodieren
enum Mark : uint8_t { M_NONE = 0, M_DOTS = 1, M_HEART = 2, M_SKIP = 3 };
struct Glyph {
  char base[3];   // ASCII-Ersatz (max. 2 Zeichen, z.B. "ss")
  Mark mark;
  uint8_t len;    // verbrauchte UTF-8-Bytes
};

static Glyph decode(const char *s) {
  Glyph gl{{0, 0, 0}, M_NONE, 1};
  uint8_t c = (uint8_t)s[0];
  if (c < 0x80) { gl.base[0] = (char)c; return gl; }
  if (c == 0xC3 && s[1]) {
    gl.len = 2;
    switch ((uint8_t)s[1]) {
      case 0xA4: gl.base[0] = 'a'; gl.mark = M_DOTS; break;  // ä
      case 0xB6: gl.base[0] = 'o'; gl.mark = M_DOTS; break;  // ö
      case 0xBC: gl.base[0] = 'u'; gl.mark = M_DOTS; break;  // ü
      case 0x84: gl.base[0] = 'A'; gl.mark = M_DOTS; break;  // Ä
      case 0x96: gl.base[0] = 'O'; gl.mark = M_DOTS; break;  // Ö
      case 0x9C: gl.base[0] = 'U'; gl.mark = M_DOTS; break;  // Ü
      case 0x9F: gl.base[0] = 's'; gl.base[1] = 's'; break;  // ß
      case 0xA9: case 0xA8: gl.base[0] = 'e'; break;         // é è
      default: gl.mark = M_SKIP;
    }
    return gl;
  }
  if (c == 0xC2 && s[1]) {  // Latin-1-Zusatz
    gl.len = 2;
    if ((uint8_t)s[1] == 0xA0) gl.base[0] = ' ';
    else if ((uint8_t)s[1] == 0xB7) gl.base[0] = '.';
    else gl.mark = M_SKIP;
    return gl;
  }
  if (c == 0xE2 && s[1] && s[2]) {
    gl.len = 3;
    uint8_t b1 = s[1], b2 = s[2];
    if (b1 == 0x99 && b2 == 0xA5) gl.mark = M_HEART;                      // ♥
    else if (b1 == 0x80 && (b2 == 0x93 || b2 == 0x94)) gl.base[0] = '-';  // – —
    else if (b1 == 0x80 && (b2 >= 0x9C && b2 <= 0x9E)) gl.base[0] = '"';  // „ “ ”
    else if (b1 == 0x80 && (b2 >= 0x98 && b2 <= 0x9A)) gl.base[0] = '\''; // ‚ ‘ ’
    else if (b1 == 0x86 && b2 == 0x92) { gl.base[0] = '-'; gl.base[1] = '>'; } // →
    else gl.mark = M_SKIP;
    return gl;
  }
  // sonstige Mehrbyte-Sequenzen überspringen
  gl.mark = M_SKIP;
  gl.len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
  for (int i = 1; i < gl.len; i++) if (!s[i]) { gl.len = i; break; }
  return gl;
}

int capHeight(const GFXfont *font) {
  const GFXglyph *gA = &font->glyph['H' - font->first];
  return -gA->yOffset;
}

static int heartScaleFor(const GFXfont *font) {
  int s = capHeight(font) / 8;
  return s < 1 ? 1 : s;
}

// Vorschub eines ASCII-Strings aus den Font-Metriken.
// (TFT_eSPI::textWidth() misst bei einem einzelnen Zeichen nur die sichtbare
//  Breite - ein Leerzeichen hätte damit die Breite 0.)
static int advanceOf(const GFXfont *font, const char *base) {
  int w = 0;
  for (const char *p = base; *p; p++) {
    uint8_t c = (uint8_t)*p;
    if (c >= font->first && c <= font->last) w += font->glyph[c - font->first].xAdvance;
  }
  return w;
}

static int glyphWidth(TFT_eSPI &g, const GFXfont *font, const Glyph &gl) {
  if (gl.mark == M_SKIP) return 0;
  if (gl.mark == M_HEART) return pixelHeartW(heartScaleFor(font)) + 2;
  return advanceOf(font, gl.base);
}

int textWidthDE(TFT_eSPI &g, const GFXfont *font, const char *s) {
  g.setFreeFont(font);
  int w = 0;
  while (*s) {
    Glyph gl = decode(s);
    w += glyphWidth(g, font, gl);
    s += gl.len;
  }
  return w;
}

int drawTextDE(TFT_eSPI &g, const GFXfont *font, const char *s, int x, int baseline,
               uint16_t color, uint16_t heartColor) {
  g.setFreeFont(font);
  g.setTextDatum(L_BASELINE);
  g.setTextColor(color);
  const int cap = capHeight(font);
  const int dot = cap >= 20 ? 4 : cap >= 14 ? 3 : 2;   // Punktgröße der Umlaute
  while (*s) {
    Glyph gl = decode(s);
    s += gl.len;
    if (gl.mark == M_SKIP) continue;
    if (gl.mark == M_HEART) {
      int sc = heartScaleFor(font);
      drawPixelHeart(g, x + 1, baseline - pixelHeartH(sc), sc, heartColor);
      x += pixelHeartW(sc) + 2;
      continue;
    }
    int w = advanceOf(font, gl.base);
    if (gl.base[0] != ' ') g.drawString(gl.base, x, baseline);
    if (gl.mark == M_DOTS) {
      // Oberkante des Grundbuchstabens aus den Font-Metriken
      const GFXglyph *gg = &font->glyph[(uint8_t)gl.base[0] - font->first];
      int top = baseline + gg->yOffset;
      int left = x + gg->xOffset;
      int gw = gg->width;
      int dy = (gl.base[0] >= 'a') ? top - dot - dot / 2 - 1 : top - dot - 1;
      g.fillRect(left + gw / 4 - dot / 2, dy, dot, dot, color);
      g.fillRect(left + (3 * gw) / 4 - dot / 2, dy, dot, dot, color);
    }
    x += w;
  }
  return x;
}

void fitTextDE(TFT_eSPI &g, const GFXfont *font, char *s, int maxW) {
  if (textWidthDE(g, font, s) <= maxW) return;
  int dotsW = textWidthDE(g, font, "...");
  // Zeichengrenzen sammeln und von hinten kürzen
  size_t n = strlen(s);
  while (n > 0) {
    // ein UTF-8-Zeichen zurück
    do { n--; } while (n > 0 && (((uint8_t)s[n]) & 0xC0) == 0x80);
    char saved = s[n];
    s[n] = 0;
    // Leerzeichen/Bindestrich am Ende vermeiden
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '-')) s[--n] = 0;
    if (textWidthDE(g, font, s) + dotsW <= maxW) { strcat(s, "..."); return; }
    (void)saved;
  }
}
