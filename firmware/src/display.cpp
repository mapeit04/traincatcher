#include "display.h"
#include "textutil.h"
#include "config.h"
#include "settings.h"

static TFT_eSPI tft;
static TFT_eSprite band(&tft);     // 320x48 Streifen für Kopf/Liste (flackerfrei)
static TFT_eSprite footer(&tft);   // 320x24 Laufband
static bool bandOk = false, footerOk = false;
static int g_yOff = 0;             // y-Versatz des aktuell gerenderten Streifens
constexpr int BAND_H = 48;

// Fonts (Adafruit-GFX FreeFonts aus TFT_eSPI)
#define F_S9   (&FreeSans9pt7b)
#define F_SB9  (&FreeSansBold9pt7b)
#define F_SB12 (&FreeSansBold12pt7b)
#define F_SB18 (&FreeSansBold18pt7b)
#define F_SB24 (&FreeSansBold24pt7b)

static inline int Y(int y) { return y - g_yOff; }   // Bildschirm-y -> Streifen-y

TFT_eSPI &displayTft() { return tft; }

void displaySetBrightness(uint8_t level) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_BACKLIGHT, level);
#else
  ledcWrite(0, level);
#endif
}

void displayBegin() {
  tft.init();
  tft.setRotation(SCREEN_ROTATION);
  tft.fillScreen(TFT_BLACK);

  // Hintergrundbeleuchtung per PWM (für den Nachtmodus)
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BACKLIGHT, 5000, 8);
#else
  ledcSetup(0, 5000, 8);
  ledcAttachPin(PIN_BACKLIGHT, 0);
#endif
  displaySetBrightness(BRIGHTNESS_DAY);

  bandOk = band.createSprite(SCR_W, BAND_H) != nullptr;
  footerOk = footer.createSprite(SCR_W, FOOTER_H) != nullptr;
  Serial.printf("[DISP] Sprites: band=%d footer=%d, Heap frei %u\n", bandOk, footerOk,
                ESP.getFreeHeap());
}

// ---------------------------------------------------------------------
// Farbtest: drei Balken mit Beschriftung. Stimmen Farben und Text?
void displayColorTest() {
  tft.fillScreen(TFT_BLACK);
  const uint16_t cols[3] = {TFT_RED, TFT_GREEN, TFT_BLUE};
  const char *names[3] = {"ROT", "GR\xC3\x9CN", "BLAU"};
  for (int i = 0; i < 3; i++) {
    tft.fillRect(0, 40 + i * 60, SCR_W, 60, cols[i]);
    drawTextDE(tft, F_SB18, names[i], 20, 40 + i * 60 + 44, TFT_WHITE);
  }
  drawTextDE(tft, F_SB12, "Farbtest  oben links", 6, 28, TFT_WHITE);
  tft.fillRect(SCR_W - 20, 0, 20, 20, TFT_YELLOW);   // Ecke oben rechts = gelb
  drawTextDE(tft, F_S9, "Ecke oben rechts gelb", 120, 234, TFT_WHITE);
}

void displayMessage(const char *title, const char *l1, const char *l2, const char *l3,
                    uint16_t titleColor) {
  tft.fillScreen(C_BG);
  tft.fillRect(0, 0, SCR_W, HEADER_H, C_HEADER);
  int tw = textWidthDE(tft, F_SB12, title);
  drawTextDE(tft, F_SB12, title, (SCR_W - tw) / 2, 28, titleColor);
  const char *lines[3] = {l1, l2, l3};
  for (int i = 0; i < 3; i++) {
    if (!lines[i] || !lines[i][0]) continue;
    char buf[80];
    strlcpy(buf, lines[i], sizeof(buf) - 4);
    fitTextDE(tft, F_SB12, buf, SCR_W - 12);
    int w = textWidthDE(tft, F_SB12, buf);
    drawTextDE(tft, F_SB12, buf, (SCR_W - w) / 2, 90 + i * 40, i == 0 ? C_TEXT : C_DIM);
  }
  displayInvalidate();
}

// ---------------------------------------------------------------------
// Bausteine (zeichnen in den aktuellen Streifen, Koordinaten = Bildschirm)

static void fmtTime(time_t t, char *out, size_t n) {
  struct tm tm;
  localtime_r(&t, &tm);
  snprintf(out, n, "%02d:%02d", tm.tm_hour, tm.tm_min);
}

static bool timeValid(time_t now) { return now > 1700000000; }

// Pfeil "→" als Grafik
static void drawArrow(TFT_eSPI &g, int x, int yMid, int len, uint16_t c) {
  g.fillRect(x, Y(yMid) - 1, len - 6, 3, c);
  g.fillTriangle(x + len - 8, Y(yMid) - 6, x + len - 8, Y(yMid) + 6, x + len, Y(yMid), c);
}

// S-Bahn-Badge im MVV-Stil (grünes abgerundetes Rechteck, weiße Schrift)
static void drawBadge(TFT_eSPI &g, const char *label, int x, int y, int w, int h,
                      const GFXfont *font) {
  g.fillRoundRect(x, Y(y), w, h, h / 2, C_SBAHN);
  int tw = textWidthDE(g, font, label);
  int cap = capHeight(font);
  drawTextDE(g, font, label, x + (w - tw) / 2, Y(y) + (h + cap) / 2, TFT_WHITE);
}

static void drawHeader(TFT_eSPI &g, time_t now) {
  g.fillRect(0, Y(0), SCR_W, HEADER_H, C_HEADER);
  drawTextDE(g, F_SB12, cfg.stationName[0] ? cfg.stationName : cfg.station, 8, Y(26), C_TEXT);
  if (timeValid(now)) {
    char hm[8];
    fmtTime(now, hm, sizeof(hm));
    int w = textWidthDE(g, F_SB18, hm);
    drawTextDE(g, F_SB18, hm, SCR_W - 8 - w, Y(30), C_TEXT);
  }
}

// Block-Überschrift "→ Ziel ........ Gleis N"
static void drawSubHeader(TFT_eSPI &g, int y, const char *name, int platform) {
  g.fillRect(0, Y(y), SCR_W, SUB_H, C_SUBHDR);
  drawArrow(g, 8, y + SUB_H / 2, 16, C_SBAHN);
  drawTextDE(g, F_SB9, name, 30, Y(y + 14), C_TEXT);
  if (platform <= 0) return;   // Gleis egal -> nicht anzeigen
  char gl[12];
  snprintf(gl, sizeof(gl), "Gleis %d", platform);
  int w = textWidthDE(g, F_S9, gl);
  drawTextDE(g, F_S9, gl, SCR_W - 6 - w, Y(y + 14), C_DIM);
}

// Minuten bis zur Abfahrt (abgerundet); <0 = schon weg
static long minutesLeft(const Departure &d, time_t now) {
  long s = (long)(d.realtimeSec - now);
  return s < 0 ? -1 : s / 60;
}

// Große Zeile (Richtung München), Höhe ROW_IN_H
static void drawRow(TFT_eSPI &g, const Departure &d, int y0, time_t now) {
  const int destX = 54, rightEdge = SCR_W - 6, minZoneX = 232;
  const int base1 = y0 + 19, base2 = y0 + 34, baseMin = y0 + 30;

  drawBadge(g, d.label, 6, y0 + 7, 40, 24, F_SB12);

  // Ziel (passt es nicht in 12pt, dann 9pt, sonst kürzen)
  char dest[48];
  strlcpy(dest, d.dest, sizeof(dest) - 4);
  const GFXfont *df = F_SB12;
  int maxW = minZoneX - destX - 4;
  if (textWidthDE(g, df, dest) > maxW) df = F_SB9;
  fitTextDE(g, df, dest, maxW);
  uint16_t destCol = d.cancelled ? C_DIM : C_TEXT;
  int endX = drawTextDE(g, df, dest, destX, Y(base1), destCol);
  if (d.cancelled)   // durchgestrichen
    g.fillRect(destX - 2, Y(base1) - capHeight(df) / 2 - 1, endX - destX + 4, 3, C_DELAY);

  // Zweite Zeile: geplante Zeit, Verspätung, Hinweis
  char line[96];
  char hm[8];
  fmtTime((time_t)d.plannedSec, hm, sizeof(hm));
  int x = drawTextDE(g, F_S9, hm, destX, Y(base2), C_DIM);
  if (d.cancelled) {
    x = drawTextDE(g, F_SB9, "  f\xC3\xA4llt aus", x, Y(base2), C_DELAY);
  } else if (d.delayMin > 0) {
    snprintf(line, sizeof(line), "  +%d", d.delayMin);
    x = drawTextDE(g, F_SB9, line, x, Y(base2), C_DELAY);
  }
  if (d.note[0]) {
    snprintf(line, sizeof(line), "  %s", d.note);
    fitTextDE(g, F_S9, line, rightEdge - x);
    drawTextDE(g, F_S9, line, x, Y(base2), C_WARN);
  }

  // Rechts: Minuten groß
  if (d.cancelled) {
    const char *t = "Ausfall";
    int w = textWidthDE(g, F_SB12, t);
    drawTextDE(g, F_SB12, t, rightEdge - w, Y(base1), C_DELAY);
  } else {
    long m = minutesLeft(d, now);
    if (m == 0) {
      int w = textWidthDE(g, F_SB18, "jetzt");
      drawTextDE(g, F_SB18, "jetzt", rightEdge - w, Y(baseMin), C_NOW);
    } else {
      char num[8];
      snprintf(num, sizeof(num), "%ld", m);
      int wm = textWidthDE(g, F_S9, "min");
      drawTextDE(g, F_S9, "min", rightEdge - wm, Y(baseMin), C_DIM);
      const GFXfont *nf = m >= 100 ? F_SB12 : F_SB18;
      int wn = textWidthDE(g, nf, num);
      drawTextDE(g, nf, num, rightEdge - wm - 4 - wn, Y(baseMin),
                 d.delayMin > 0 ? C_DELAY : C_TEXT);
    }
  }
  g.drawFastHLine(0, Y(y0 + ROW_IN_H - 1), SCR_W, C_LINE);
}

// Kleines S-Bahn-Badge (eingebaute Schrift 2, passt in 15 px Höhe)
static void drawSmallBadge(TFT_eSPI &g, const char *label, int x, int y) {
  g.fillRoundRect(x, Y(y), 30, 15, 7, C_SBAHN);
  g.setTextFont(2);
  g.setTextDatum(MC_DATUM);
  g.setTextColor(TFT_WHITE);
  g.drawString(label, x + 15, Y(y) + 8);
}

// Kleine einzeilige Zeile (Richtung Starnberg), Höhe ROW_OUT_H
static void drawRowSmall(TFT_eSPI &g, const Departure &d, int y0, time_t now) {
  const int destX = 42, rightEdge = SCR_W - 6, base = y0 + 14;
  drawSmallBadge(g, d.label, 6, y0 + 2);

  // rechts: Minuten bzw. "jetzt"/"Ausfall"
  char right[16];
  uint16_t rc = C_TEXT;
  long m = minutesLeft(d, now);
  if (d.cancelled) { strcpy(right, "Ausfall"); rc = C_DELAY; }
  else if (m == 0) { strcpy(right, "jetzt"); rc = C_NOW; }
  else { snprintf(right, sizeof(right), "%ld min", m); if (d.delayMin > 0) rc = C_DELAY; }
  int rw = textWidthDE(g, F_SB9, right);
  drawTextDE(g, F_SB9, right, rightEdge - rw, Y(base), rc);

  // Mitte: geplante Zeit + Verspätung (feste Spalte)
  char mid[16], hm[8];
  fmtTime((time_t)d.plannedSec, hm, sizeof(hm));
  const int midX = 196;
  int x = drawTextDE(g, F_S9, hm, midX, Y(base), C_DIM);
  if (d.delayMin > 0 && !d.cancelled) {
    snprintf(mid, sizeof(mid), " +%d", d.delayMin);
    drawTextDE(g, F_SB9, mid, x, Y(base), C_DELAY);
  }

  // Ziel
  char dest[48];
  strlcpy(dest, d.dest, sizeof(dest) - 4);
  fitTextDE(g, F_SB9, dest, midX - destX - 6);
  int endX = drawTextDE(g, F_SB9, dest, destX, Y(base), d.cancelled ? C_DIM : C_TEXT);
  if (d.cancelled) g.fillRect(destX - 1, Y(base) - 7, endX - destX + 2, 2, C_DELAY);
  g.drawFastHLine(0, Y(y0 + ROW_OUT_H - 1), SCR_W, C_LINE);
}

// Zentrierter Hinweis im Listenbereich
static void drawCenterNote(TFT_eSPI &g, const char *l1, const char *l2, uint16_t c1) {
  int w = textWidthDE(g, F_SB12, l1);
  drawTextDE(g, F_SB12, l1, (SCR_W - w) / 2, Y(112), c1);
  if (l2 && l2[0]) {
    char buf[80];
    strlcpy(buf, l2, sizeof(buf) - 4);
    fitTextDE(g, F_S9, buf, SCR_W - 16);
    w = textWidthDE(g, F_S9, buf);
    drawTextDE(g, F_S9, buf, (SCR_W - w) / 2, Y(142), C_DIM);
  }
}

// Sichtbare (noch nicht abgefahrene) Abfahrten auswählen
static int visibleDeps(const ApiSnapshot &s, time_t now, bool outbound, const Departure **out,
                       int maxN) {
  int n = 0;
  for (int i = 0; i < s.count && n < maxN; i++) {
    const Departure &d = s.deps[i];
    if (d.outbound != outbound) continue;
    time_t t = d.cancelled ? (time_t)d.plannedSec : (time_t)d.realtimeSec;
    if (t < now) continue;
    out[n++] = &d;
  }
  return n;
}

// Liefert einen Grund, warum keine Liste gezeigt werden kann (oder nullptr)
static bool problemText(const ApiSnapshot &s, time_t now, bool wifiOk, const char **l1,
                        const char **l2, uint16_t *col) {
  static char detail[80];
  bool stale = s.lastSuccess == 0 || (timeValid(now) && now - s.lastSuccess > DATA_STALE_SEC);
  if (!stale && timeValid(now)) return false;
  *col = C_WARN;
  if (!wifiOk) {
    *l1 = "Kein WLAN";
    *l2 = "Verbinde neu ... (Router an?)";
  } else if (!timeValid(now)) {
    *l1 = "Uhrzeit wird geholt ...";
    *l2 = "";
    *col = C_DIM;
  } else if (s.status == API_STARTING) {
    *l1 = "Lade Abfahrten ...";
    *l2 = "";
    *col = C_DIM;
  } else {
    *l1 = "MVG nicht erreichbar";
    snprintf(detail, sizeof(detail), "%s - neuer Versuch l\xC3\xA4uft", s.errorText);
    *l2 = detail;
  }
  return true;
}

static void drawList(TFT_eSPI &g, const ApiSnapshot &s, time_t now, bool wifiOk) {
  const char *l1, *l2;
  uint16_t col;
  if (problemText(s, now, wifiOk, &l1, &l2, &col)) { drawCenterNote(g, l1, l2, col); return; }
  // Oberer Block (groß)
  drawSubHeader(g, Y_SUB_IN, cfg.dirIn, cfg.platformIn);
  const Departure *v[ROWS_IN > ROWS_OUT ? ROWS_IN : ROWS_OUT];
  int n = visibleDeps(s, now, false, v, ROWS_IN);
  if (n == 0) drawTextDE(g, F_S9, "keine Abfahrten", 54, Y(Y_ROWS_IN + 24), C_DIM);
  for (int i = 0; i < n; i++) drawRow(g, *v[i], Y_ROWS_IN + i * ROW_IN_H, now);

  // Unterer Block (kleiner)
  drawSubHeader(g, Y_SUB_OUT, cfg.dirOut, cfg.platformOut);
  n = visibleDeps(s, now, true, v, ROWS_OUT);
  if (n == 0) drawTextDE(g, F_S9, "keine Abfahrten", 42, Y(Y_ROWS_OUT + 14), C_DIM);
  for (int i = 0; i < n; i++) drawRowSmall(g, *v[i], Y_ROWS_OUT + i * ROW_OUT_H, now);
}

// Großansicht: "nächster Zug in X min"
static void drawBig(TFT_eSPI &g, const ApiSnapshot &s, time_t now, bool wifiOk) {
  const char *l1, *l2;
  uint16_t col;
  if (problemText(s, now, wifiOk, &l1, &l2, &col)) { drawCenterNote(g, l1, l2, col); return; }
  const Departure *v[2];
  // nächsten nicht ausgefallenen Zug suchen
  const Departure *all[MAX_DEPS];
  int n = visibleDeps(s, now, false, all, MAX_DEPS), k = 0;   // nur oberer Block
  for (int i = 0; i < n && k < 2; i++) if (!all[i]->cancelled) v[k++] = all[i];
  char sub[48];
  snprintf(sub, sizeof(sub), "Richtung %s", cfg.dirIn);
  if (k == 0) { drawCenterNote(g, "Keine Abfahrten", sub, C_DIM); return; }

  const Departure &d = *v[0];
  char head[64];
  snprintf(head, sizeof(head), "N\xC3\xA4" "chster Zug Richtung %s", cfg.dirIn);
  fitTextDE(g, F_SB9, head, SCR_W - 8);
  int w = textWidthDE(g, F_SB9, head);
  drawTextDE(g, F_SB9, head, (SCR_W - w) / 2, Y(62), C_DIM);

  long m = minutesLeft(d, now);
  if (m == 0) {
    w = textWidthDE(g, F_SB24, "jetzt");
    drawTextDE(g, F_SB24, "jetzt", (SCR_W - w) / 2, Y(132), C_NOW);
  } else {
    char num[8];
    snprintf(num, sizeof(num), "%ld", m);
    g.setTextSize(2);   // FreeFont doppelt skaliert
    int wn = textWidthDE(g, F_SB24, num);
    int wm = textWidthDE(g, F_SB18, " min") / 2;   // (Breite bei Size 2 /2 = Size 1)
    int x0 = (SCR_W - wn - wm) / 2;
    drawTextDE(g, F_SB24, num, x0, Y(142), d.delayMin > 0 ? C_DELAY : C_TEXT);
    g.setTextSize(1);
    drawTextDE(g, F_SB18, " min", x0 + wn, Y(142), C_DIM);
  }

  // Linie + Ziel
  char dest[48];
  strlcpy(dest, d.dest, sizeof(dest) - 4);
  fitTextDE(g, F_SB12, dest, SCR_W - 70);
  int dw = textWidthDE(g, F_SB12, dest);
  int x0 = (SCR_W - (44 + dw)) / 2;
  drawBadge(g, d.label, x0, 156, 38, 24, F_SB12);
  drawTextDE(g, F_SB12, dest, x0 + 44, Y(176), C_TEXT);

  // danach
  char line[64], hm[8];
  fmtTime((time_t)d.realtimeSec, hm, sizeof(hm));
  if (k > 1) {
    char hm2[8];
    fmtTime((time_t)v[1]->realtimeSec, hm2, sizeof(hm2));
    snprintf(line, sizeof(line), "ab %s%s  -  danach %ld min", hm,
             d.delayMin > 0 ? "*" : "", minutesLeft(*v[1], now));
  } else {
    snprintf(line, sizeof(line), "ab %s", hm);
  }
  w = textWidthDE(g, F_S9, line);
  drawTextDE(g, F_S9, line, (SCR_W - w) / 2, Y(205), C_DIM);
  if (d.delayMin > 0) {
    char dl[12];
    snprintf(dl, sizeof(dl), "+%d", d.delayMin);
    drawTextDE(g, F_SB9, dl, (SCR_W + w) / 2 + 6, Y(205), C_DELAY);
  }
}

void displayDrawMain(const ApiSnapshot &snap, time_t now, View view, bool wifiOk) {
  if (!bandOk) return;
  // Bildschirm 0..FOOTER_Y in 48-px-Streifen rendern und übertragen
  for (g_yOff = 0; g_yOff < FOOTER_Y; g_yOff += BAND_H) {
    band.fillSprite(C_BG);
    drawHeader(band, now);
    if (view == VIEW_LIST) drawList(band, snap, now, wifiOk);
    else drawBig(band, snap, now, wifiOk);
    int h = min(BAND_H, FOOTER_Y - g_yOff);
    band.pushSprite(0, g_yOff, 0, 0, SCR_W, h);
  }
  g_yOff = 0;
}

// ---------------------------------------------------------------------
// Footer: Laufband mit Störungsmeldungen oder Statuszeile

static char tickerText[320] = "";
static int tickerW = 0;
static uint32_t tickerStart = 0;
static uint32_t lastFooterDraw = 0;
static bool footerDirty = true;

void displayInvalidate() { footerDirty = true; }

void displayFooter(const ApiSnapshot &s, time_t now, bool wifiOk) {
  if (!footerOk) return;
  uint32_t ms = millis();
  bool scrolling = s.ticker[0] != 0;

  if (strcmp(tickerText, s.ticker) != 0) {   // neuer Text
    strlcpy(tickerText, s.ticker, sizeof(tickerText));
    tickerW = scrolling ? textWidthDE(footer, F_S9, tickerText) : 0;
    tickerStart = ms;
    footerDirty = true;
  }
  // Laufband: ~25 fps; Statuszeile: 1x pro Sekunde
  uint32_t interval = scrolling ? 40 : 1000;
  if (!footerDirty && ms - lastFooterDraw < interval) return;
  lastFooterDraw = ms;
  footerDirty = false;

  footer.fillSprite(rgb(20, 24, 40));
  footer.drawFastHLine(0, 0, SCR_W, C_LINE);
  const int base = 18;

  if (scrolling) {
    // Text läuft von rechts nach links (60 px/s), dann von vorn
    const int boxW = 22;
    int period = tickerW + SCR_W;
    int off = (int)(((ms - tickerStart) * 60 / 1000) % period);
    drawTextDE(footer, F_S9, tickerText, SCR_W - off, base, C_WARN);
    // festes Warn-Symbol links
    footer.fillRect(0, 1, boxW, FOOTER_H - 1, C_WARN);
    footer.fillTriangle(11, 4, 3, 19, 19, 19, TFT_BLACK);
    footer.fillRect(10, 9, 3, 6, C_WARN);
    footer.fillRect(10, 16, 3, 2, C_WARN);
  } else {
    char line[80];
    if (!wifiOk) {
      drawTextDE(footer, F_S9, "Kein WLAN - verbinde neu ...", 6, base, C_WARN);
    } else if (s.status == API_ERROR && s.lastSuccess) {
      snprintf(line, sizeof(line), "%s - neuer Versuch ...", s.errorText);
      drawTextDE(footer, F_S9, line, 6, base, C_WARN);
    } else if (s.lastSuccess) {
      struct tm tm;
      localtime_r(&s.lastSuccess, &tm);
      snprintf(line, sizeof(line), "Stand %02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
      drawTextDE(footer, F_S9, line, 6, base, C_DIM);
    }
    drawPixelHeart(footer, SCR_W - 24, 5, 2, TFT_RED);
  }
  footer.pushSprite(0, FOOTER_Y);
}
