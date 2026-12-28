#include "animation.h"
#include "config.h"
#include "display.h"
#include "textutil.h"
#include "settings.h"
#include <math.h>
#include "couple_art.h"
#include "singer_art.h"

// ---------------------------------------------------------------------
// Geometrie des Zug-Streifens (y relativ zur Oberkante des Streifens)
constexpr int FIG_SPACE = 15;          // Platz über dem Dach für das Pärchen
constexpr int STRIP_H   = 97 + FIG_SPACE;   // gerade Zahl (teilbar fuer Teil-Sprites)
constexpr int STRIP_Y   = 66;          // Position auf dem Bildschirm
constexpr int WIRE_Y    = 3;           // Oberleitung
constexpr int ROOF_Y    = 15 + FIG_SPACE;
constexpr int BODY_TOP  = 19 + FIG_SPACE;
constexpr int BODY_BOT  = 77 + FIG_SPACE;
constexpr int WIN_TOP   = 23 + FIG_SPACE, WIN_BOT = 33 + FIG_SPACE;   // Fensterband
constexpr int TEXT_BASE = 62 + FIG_SPACE;   // Grundlinie des Schriftzugs
constexpr int STRIPE_Y  = 71 + FIG_SPACE;   // roter Zierstreifen unten
constexpr int WHEEL_Y   = 84 + FIG_SPACE, WHEEL_R = 6;
constexpr int RAIL_Y    = 90 + FIG_SPACE;
constexpr int GAP       = 6;           // Abstand zwischen Waggons
constexpr int DOOR_ZONE = 26;          // Platz für Türen an jedem Wagenende
constexpr int LOK_W     = 118;
constexpr int MAX_SEG_W = 230;         // max. Textbreite pro Waggon

#define F_TEXT (&FreeSansBold18pt7b)   // Schriftzug (gut lesbar aus ein paar Metern)

// Farben
constexpr uint16_t C_BODY    = rgb(245, 245, 242);
constexpr uint16_t C_RED     = rgb(220, 20, 30);
constexpr uint16_t C_ROOF    = rgb(150, 155, 160);
constexpr uint16_t C_WINDOW  = rgb(38, 52, 72);
constexpr uint16_t C_WINREF  = rgb(90, 115, 145);
constexpr uint16_t C_UNDER   = rgb(45, 45, 50);
constexpr uint16_t C_WHEEL   = rgb(60, 60, 66);
constexpr uint16_t C_RIM     = rgb(150, 150, 158);
constexpr uint16_t C_LETTER  = rgb(25, 30, 60);   // Schrift dunkel auf Weiß
constexpr uint16_t C_RAIL    = rgb(170, 170, 180);
constexpr uint16_t C_SLEEPER = rgb(100, 70, 45);

// Himmel/Boden je nach Tageszeit
static uint16_t cSky, cGround, cCaption, cWire;

// ---------------------------------------------------------------------
// Text auf Waggons verteilen
constexpr int MAX_CARS = 6;
static char segText[MAX_CARS][64];
static int segW[MAX_CARS];
static int nSeg = 0;
static int carX[MAX_CARS + 1], carW[MAX_CARS + 1];   // relativ zum Zugende (links)
static int trainLen = 0;

static void splitText(TFT_eSPI &g) {
  // Explizite Trennung mit '|' möglich, sonst automatisch
  static char words[16][40];
  static int ww[16];
  int n = 0;
  const char *src = cfg.text;
  bool explicitSplit = strchr(src, '|') != nullptr;

  if (explicitSplit) {
    nSeg = 0;
    const char *p = src;
    while (*p && nSeg < MAX_CARS) {
      const char *e = strchr(p, '|');
      size_t len = e ? (size_t)(e - p) : strlen(p);
      len = min(len, sizeof(segText[0]) - 1);
      memcpy(segText[nSeg], p, len);
      segText[nSeg][len] = 0;
      segW[nSeg] = textWidthDE(g, F_TEXT, segText[nSeg]);
      nSeg++;
      if (!e) break;
      p = e + 1;
    }
    return;
  }

  // Wörter zerlegen
  const char *p = src;
  while (*p && n < 16) {
    while (*p == ' ') p++;
    if (!*p) break;
    int len = 0;
    while (p[len] && p[len] != ' ' && len < 39) len++;
    memcpy(words[n], p, len);
    words[n][len] = 0;
    ww[n] = textWidthDE(g, F_TEXT, words[n]);
    n++;
    p += len;
  }
  int space = textWidthDE(g, F_TEXT, " ");

  // Dynamische Programmierung (wie Blocksatz "min raggedness"):
  // möglichst gleichmäßig gefüllte Waggons, keiner breiter als MAX_SEG_W
  static long cost[17];
  static int brk[17];
  cost[n] = 0;
  for (int i = n - 1; i >= 0; i--) {
    cost[i] = LONG_MAX;
    int w = 0;
    for (int j = i; j < n; j++) {
      w += ww[j] + (j > i ? space : 0);
      if (w > MAX_SEG_W && j > i) break;
      long slack = max(0, MAX_SEG_W - w);
      long c = slack * slack + 20000 + cost[j + 1];   // + Strafe pro Waggon
      if (c < cost[i]) { cost[i] = c; brk[i] = j + 1; }
    }
  }
  nSeg = 0;
  for (int i = 0; i < n && nSeg < MAX_CARS; i = brk[i]) {
    segText[nSeg][0] = 0;
    for (int j = i; j < brk[i]; j++) {
      if (j > i) strlcat(segText[nSeg], " ", sizeof(segText[0]));
      strlcat(segText[nSeg], words[j], sizeof(segText[0]));
    }
    segW[nSeg] = textWidthDE(g, F_TEXT, segText[nSeg]);
    nSeg++;
  }
}

// Wagenfolge im Bild von links nach rechts. Der Text steht immer in Lesereihenfolge
// (Wagen 1 links); nur die Seite des Triebkopfs hängt von der Fahrtrichtung ab:
//  links->rechts (Ri. München):   [Wagen1][Wagen2][Wagen3][Lok>]
//  rechts->links (Ri. Starnberg): [<Lok][Wagen1][Wagen2][Wagen3]
static bool lokLeft = false;

static void layoutTrain(bool leftToRight) {
  lokLeft = !leftToRight;
  int x = 0;
  if (lokLeft) { carX[nSeg] = 0; x = LOK_W + GAP; }
  for (int i = 0; i < nSeg; i++) {
    carX[i] = x;
    carW[i] = max(150, segW[i] + 2 * DOOR_ZONE + 16);
    x += carW[i] + GAP;
  }
  if (!lokLeft) { carX[nSeg] = x; trainLen = x + LOK_W; }
  else trainLen = x - GAP;
  carW[nSeg] = LOK_W;
}

// ---------------------------------------------------------------------
// Zeichenfunktionen (yo = y-Versatz des aktuellen Teilstreifens)

static void drawWheel(TFT_eSPI &g, int cx, int cy, float ang) {
  g.fillCircle(cx, cy, WHEEL_R, C_WHEEL);
  g.drawCircle(cx, cy, WHEEL_R, C_RIM);
  // zwei Speichen -> Drehung sichtbar
  for (int k = 0; k < 2; k++) {
    float a = ang + k * (float)M_PI / 2;
    int dx = (int)roundf(cosf(a) * (WHEEL_R - 1)), dy = (int)roundf(sinf(a) * (WHEEL_R - 1));
    g.drawLine(cx - dx, cy - dy, cx + dx, cy + dy, C_RIM);
  }
  g.fillCircle(cx, cy, 1, TFT_LIGHTGREY);
}

static void drawBogie(TFT_eSPI &g, int cx, int yo, float ang) {
  g.fillRect(cx - 15, BODY_BOT - yo, 30, 5, C_UNDER);
  drawWheel(g, cx - 8, WHEEL_Y - yo, ang);
  drawWheel(g, cx + 8, WHEEL_Y - yo, ang);
}

static void drawWindows(TFT_eSPI &g, int x0, int x1, int yo) {
  for (int x = x0; x + 18 <= x1; x += 24) {
    g.fillRect(x, WIN_TOP - yo, 20, WIN_BOT - WIN_TOP, C_WINDOW);
    g.drawFastHLine(x + 2, WIN_TOP + 2 - yo, 7, C_WINREF);   // Spiegelung
  }
}

static void drawDoor(TFT_eSPI &g, int x, int yo) {
  g.fillRect(x, WIN_TOP - 2 - yo, 14, BODY_BOT - WIN_TOP + 2, C_RED);
  g.fillRect(x + 3, WIN_TOP + 1 - yo, 8, 14, C_WINDOW);
  g.drawFastVLine(x + 7, WIN_TOP + 16 - yo, BODY_BOT - WIN_TOP - 17, rgb(150, 10, 20));
}

// Ein Mittelwagen mit Text. tailSide: -1 = kein Zugende, 0 = Ende links, 1 = Ende rechts
static void drawCar(TFT_eSPI &g, int x, int w, const char *text, int tw, int tailSide, int yo,
                    float ang) {
  g.fillRoundRect(x + 3, ROOF_Y - yo, w - 6, 6, 3, C_ROOF);
  g.fillRoundRect(x, BODY_TOP - yo, w, BODY_BOT - BODY_TOP, 5, C_BODY);
  g.fillRect(x, STRIPE_Y - yo, w, BODY_BOT - STRIPE_Y, C_RED);
  drawWindows(g, x + DOOR_ZONE + 4, x + w - DOOR_ZONE - 2, yo);
  drawDoor(g, x + 7, yo);
  drawDoor(g, x + w - 21, yo);
  if (tailSide == 0) g.fillRect(x, STRIPE_Y - 8 - yo, 3, 5, C_RED);           // Schlusslicht
  if (tailSide == 1) g.fillRect(x + w - 3, STRIPE_Y - 8 - yo, 3, 5, C_RED);
  // Schriftzug mittig zwischen den Türen – immer normal lesbar
  drawTextDE(g, F_TEXT, text, x + (w - tw) / 2, TEXT_BASE - yo, C_LETTER, C_RED);
  drawBogie(g, x + 30, yo, ang);
  drawBogie(g, x + w - 30, yo, ang);
}

// Hilfe zum Spiegeln: xr = x-Position relativ zur Lok, so gezeichnet als ob die Front
// rechts wäre; bei mirror wird horizontal gespiegelt.
struct Mir {
  int x, w; bool m;
  int X(int xr, int ww = 1) const { return m ? x + w - xr - ww : x + xr; }   // Rechteck
  int P(int xr) const { return m ? x + w - 1 - xr : x + xr; }                 // Punkt
};

// Triebkopf mit Führerstand, S-Bahn-Logo und Stromabnehmer.
// mirror = false: Front rechts (fährt nach rechts), true: Front links
static void drawLok(TFT_eSPI &g, int x, bool mirror, int yo, float ang, uint32_t frame) {
  const int w = LOK_W;
  Mir M{x, w, mirror};
  // Stromabnehmer (Pantograph) bis zur Oberleitung
  int px = 40;
  g.drawLine(M.P(px - 8), ROOF_Y - yo, M.P(px + 6), (ROOF_Y + WIRE_Y) / 2 - yo, C_UNDER);
  g.drawLine(M.P(px + 6), (ROOF_Y + WIRE_Y) / 2 - yo, M.P(px - 4), WIRE_Y + 1 - yo, C_UNDER);
  g.drawFastHLine(M.X(px - 12, 18), WIRE_Y + 1 - yo, 18, C_UNDER);
  if ((frame * 7) % 23 < 3)   // gelegentliche Funken am Fahrdraht
    g.fillRect(M.X(px - 6 + (int)(frame % 9), 2), WIRE_Y - yo, 2, 2, TFT_YELLOW);

  g.fillRoundRect(M.X(3, w - 20), ROOF_Y - yo, w - 20, 6, 3, C_ROOF);
  // Wagenkasten
  g.fillRoundRect(M.X(0, w - 24), BODY_TOP - yo, w - 24, BODY_BOT - BODY_TOP, 5, C_BODY);
  // Front (rot, abgerundet)
  g.fillRoundRect(M.X(w - 40, 40), BODY_TOP - yo, 40, BODY_BOT - BODY_TOP, 14, C_RED);
  g.fillRect(M.X(w - 40, 14), BODY_TOP - yo, 14, BODY_BOT - BODY_TOP, C_RED);
  // Frontscheibe (schräg)
  g.fillTriangle(M.P(w - 30), WIN_TOP - yo, M.P(w - 12), WIN_TOP - yo, M.P(w - 4),
                 WIN_BOT + 10 - yo, C_WINDOW);
  g.fillRect(M.X(w - 30, 18), WIN_TOP - yo, 18, WIN_BOT + 10 - WIN_TOP, C_WINDOW);
  g.drawFastHLine(M.X(w - 26, 10), WIN_TOP + 3 - yo, 10, C_WINREF);
  // Scheinwerfer + Schürze
  g.fillRect(M.X(w - 8, 5), STRIPE_Y - 6 - yo, 5, 4, rgb(255, 250, 200));
  g.fillRect(M.X(w - 8, 7), BODY_BOT - 4 - yo, 7, 2, C_UNDER);
  // Zierstreifen, Fenster, Tür
  g.fillRect(M.X(0, w - 30), STRIPE_Y - yo, w - 30, BODY_BOT - STRIPE_Y, C_RED);
  for (int wx = 8; wx + 18 <= 40; wx += 24) {
    g.fillRect(M.X(wx, 20), WIN_TOP - yo, 20, WIN_BOT - WIN_TOP, C_WINDOW);
    g.drawFastHLine(M.X(wx + 2, 7), WIN_TOP + 2 - yo, 7, C_WINREF);
  }
  drawDoor(g, M.X(w - 58, 14), yo);
  // grünes S-Bahn-Logo (Buchstabe nicht gespiegelt)
  int lx = M.P(54), ly = 52 + FIG_SPACE - yo;
  g.fillCircle(lx, ly, 12, C_SBAHN);
  g.drawCircle(lx, ly, 12, TFT_WHITE);
  int sw = textWidthDE(g, &FreeSansBold12pt7b, "S");
  drawTextDE(g, &FreeSansBold12pt7b, "S", lx - sw / 2, ly + 8, TFT_WHITE);

  drawBogie(g, M.P(26), yo, ang);
  drawBogie(g, M.P(w - 34), yo, ang);
}

// ---------------------------------------------------------------------
// Pärchen auf dem Wagendach: Junge mit braunen Locken vorne, Mädchen mit braunen
// Haaren umarmt ihn von hinten, ihre Haare wehen im Fahrtwind (2 Phasen).
static uint16_t coupleColor(char c) {
  switch (c) {
    case 'H': return rgb(70, 40, 20);     // Locken dunkel
    case 'C': return rgb(115, 70, 35);    // Locken hell
    case 'h': return rgb(125, 72, 38);    // ihre Haare
    case 'L': return rgb(170, 110, 60);   // Haar-Glanz
    case 'S': return rgb(242, 200, 165);  // Haut
    case 'E': return rgb(30, 20, 20);     // Auge
    case 'R': return rgb(240, 130, 130);  // Wange
    case 'M': return rgb(170, 50, 60);    // Mund
    case 'B': return rgb(40, 95, 190);    // sein Shirt
    case 'P': return rgb(40, 50, 95);     // Jeans
    case 'K': return rgb(25, 25, 25);     // Schuhe
    case 'G': return rgb(230, 90, 140);   // ihr Shirt
    case 'D': return rgb(150, 30, 60);    // ihr Rock
    default:  return 0;
  }
}

constexpr int FIG_SCALE = 2;

// cx = Mitte, Füße/Po auf dem Dach. mirror = Blick nach links (Fahrt nach links)
static void drawCouple(TFT_eSPI &g, int cx, bool mirror, int yo, uint32_t frame) {
  const char *const *art = ((frame / 6) % 2) ? COUPLE_A : COUPLE_B;   // Haare flattern
  const int w = COUPLE_W * FIG_SCALE;
  const int x0 = cx - w / 2;
  const int y0 = ROOF_Y - COUPLE_H * FIG_SCALE - yo;
  for (int r = 0; r < COUPLE_H; r++) {
    const char *row = art[r];
    for (int c = 0; c < COUPLE_W; c++) {
      char ch = row[c];
      if (ch == '.') continue;
      int px = mirror ? x0 + (COUPLE_W - 1 - c) * FIG_SCALE : x0 + c * FIG_SCALE;
      g.fillRect(px, y0 + r * FIG_SCALE, FIG_SCALE, FIG_SCALE, coupleColor(ch));
    }
  }
}

// ---------------------------------------------------------------------
// Wiese unter dem Gleis: dünner Sänger mit langen blonden Haaren, Mikro, Lautsprecher,
// Musiknoten – und ab und zu ein Furz.
constexpr int SING_W = 132;
constexpr int SING_X = SCR_W - SING_W - 2;
constexpr int SING_Y = STRIP_Y + STRIP_H;          // direkt unter dem Zug-Streifen
constexpr int SING_H = SCR_H - SING_Y;
constexpr int FART_PERIOD = 2600, FART_START = 1300, FART_LEN = 800;   // ms

static uint16_t singerColor(char c) {
  switch (c) {
    case 'Y': return rgb(245, 215, 110);  // blonde Haare
    case 'y': return rgb(205, 170, 70);
    case 'S': return rgb(242, 200, 165);  // Haut
    case 'E': return rgb(30, 20, 20);
    case 'M': return rgb(120, 20, 30);    // offener Mund
    case 'T': return rgb(60, 160, 90);    // T-Shirt
    case 'J': return rgb(50, 60, 110);    // Jeans
    case 'K': return rgb(30, 30, 30);     // Schuhe
    case 'g': return rgb(190, 190, 200);  // Mikrofonkopf
    case 'k': return rgb(40, 40, 45);     // Mikrofongriff
    default:  return 0;
  }
}

static void drawNote(TFT_eSPI &g, int x, int y, uint16_t c) {
  g.fillCircle(x, y, 2, c);
  g.drawFastVLine(x + 2, y - 8, 8, c);
  g.drawLine(x + 2, y - 8, x + 5, y - 5, c);
}

static void renderSinger(TFT_eSPI &g, uint32_t t, bool night) {
  g.fillRect(0, 0, SING_W, SING_H, cGround);
  // ein paar Grasbüschel
  uint16_t grass = night ? rgb(30, 60, 35) : rgb(50, 105, 45);
  for (int gx = 6; gx < SING_W; gx += 23) {
    g.drawLine(gx, SING_H - 3, gx - 2, SING_H - 8, grass);
    g.drawLine(gx, SING_H - 3, gx + 2, SING_H - 9, grass);
  }

  // Lautsprecher (Membranen pulsieren im Takt)
  const int spX = 4, spY = SING_H - 40;
  int pulse = (t / 90) % 2;
  g.fillRoundRect(spX, spY, 26, 38, 3, rgb(25, 25, 28));
  g.drawRoundRect(spX, spY, 26, 38, 3, rgb(90, 90, 95));
  g.fillCircle(spX + 13, spY + 11, 5 + pulse, rgb(110, 110, 120));
  g.fillCircle(spX + 13, spY + 11, 2, rgb(40, 40, 45));
  g.fillCircle(spX + 13, spY + 27, 8 + pulse, rgb(110, 110, 120));
  g.fillCircle(spX + 13, spY + 27, 3, rgb(40, 40, 45));

  // Furz-Timing; beim Furz hüpft er kurz
  uint32_t ft = t % FART_PERIOD;
  bool farting = ft >= FART_START && ft < FART_START + FART_LEN;
  float q = farting ? (ft - FART_START) / (float)FART_LEN : 0;
  int hop = (farting && q < 0.2f) ? 2 : 0;

  // Sänger (Mund auf/zu im Wechsel)
  const int bx = 42, by = SING_H - SINGER_H * 2 - 2 - hop;
  bool mouthOpen = (t / 180) % 2;
  for (int r = 0; r < SINGER_H; r++)
    for (int c = 0; c < SINGER_W; c++) {
      char ch = SINGER[r][c];
      if (ch == '.') continue;
      if (ch == 'M' && !mouthOpen) ch = 'S';
      g.fillRect(bx + c * 2, by + r * 2, 2, 2, singerColor(ch));
    }

  // Musiknoten steigen vom Mikro auf
  uint16_t nc = night ? rgb(230, 230, 255) : rgb(30, 30, 70);
  for (int i = 0; i < 3; i++) {
    float p = ((t + i * 600) % 1800) / 1800.0f;
    int nx = bx + 2 - (int)(p * 26) + (int)(sinf(p * 9 + i) * 3);
    int ny = by + 8 - (int)(p * 22);
    drawNote(g, nx, ny, nc);
  }

  // Furzwolke hinten raus + "pffrt!"
  if (farting) {
    int ox = bx + 20, oy = by + 32;
    for (int k = 0; k < 3; k++) {
      float qq = q - k * 0.15f;
      if (qq <= 0) continue;
      int r = 3 + (int)(qq * 6);
      uint16_t col = k == 1 ? rgb(170, 175, 90) : rgb(140, 155, 70);
      g.fillCircle(ox + (int)(qq * 46) + k * 4, oy - (int)(qq * 8) - k * 2, r, col);
    }
    if (q < 0.75f) drawTextDE(g, &FreeSansBold9pt7b, "pffrt!", bx + 40, by + 18,
                              night ? rgb(255, 230, 120) : rgb(90, 60, 20));
  }
}

// Kompletter Streifen: Himmel, Oberleitung, Gleis, Zug
static void renderStrip(TFT_eSPI &g, int trainX, int yo, float ang, uint32_t frame) {
  g.fillRect(0, 0 - yo, SCR_W, RAIL_Y, cSky);
  g.fillRect(0, RAIL_Y - yo, SCR_W, STRIP_H - RAIL_Y, cGround);
  // Oberleitungsmasten (hinter dem Zug)
  for (int mx = 40; mx < SCR_W; mx += 160) g.fillRect(mx, 0 - yo, 3, RAIL_Y, cWire);
  g.drawFastHLine(0, WIRE_Y - yo, SCR_W, cWire);
  // Gleis: Schwellen + Schiene
  for (int sx = 2; sx < SCR_W; sx += 12) g.fillRect(sx, RAIL_Y + 2 - yo, 7, 4, C_SLEEPER);
  g.fillRect(0, RAIL_Y - yo, SCR_W, 2, C_RAIL);

  // Faltenbälge: links von jedem Fahrzeug, das nicht ganz links steht
  for (int i = 0; i <= nSeg; i++) {
    if (carX[i] == 0) continue;
    int gx = trainX + carX[i] - GAP;
    if (gx + GAP < 0 || gx > SCR_W) continue;
    g.fillRect(gx - 2, WIN_TOP - yo, GAP + 4, STRIPE_Y - WIN_TOP, C_UNDER);
  }
  // Wagen (nur sichtbare zeichnen). Zugende = der Wagen auf der Seite ohne Lok
  for (int i = 0; i < nSeg; i++) {
    int x = trainX + carX[i];
    if (x + carW[i] < 0 || x > SCR_W) continue;
    int tail = -1;
    if (!lokLeft && i == 0) tail = 0;
    if (lokLeft && i == nSeg - 1) tail = 1;
    drawCar(g, x, carW[i], segText[i], segW[i], tail, yo, ang);
  }
  int lx = trainX + carX[nSeg];
  if (lx + LOK_W >= 0 && lx <= SCR_W) drawLok(g, lx, lokLeft, yo, ang, frame);
  // Pärchen auf dem mittleren Wagen, Blick in Fahrtrichtung
  int mid = nSeg / 2;
  int cx = trainX + carX[mid] + carW[mid] / 2;
  if (cx > -COUPLE_W * FIG_SCALE && cx < SCR_W + COUPLE_W * FIG_SCALE)
    drawCouple(g, cx, lokLeft, yo, frame);
}

// ---------------------------------------------------------------------
void animationRun(TFT_eSPI &tft, const char *caption, bool night, bool leftToRight) {
  cSky = night ? rgb(10, 18, 45) : rgb(120, 175, 230);
  cGround = night ? rgb(20, 40, 25) : rgb(70, 130, 60);
  cCaption = night ? rgb(220, 225, 255) : rgb(10, 30, 70);
  cWire = night ? rgb(70, 75, 90) : rgb(80, 85, 95);

  splitText(tft);
  layoutTrain(leftToRight);

  // Statischer Hintergrund (einmalig, ohne Puffer)
  tft.fillRect(0, 0, SCR_W, STRIP_Y + RAIL_Y, cSky);
  tft.fillRect(0, STRIP_Y + RAIL_Y, SCR_W, SCR_H - STRIP_Y - RAIL_Y, cGround);
  if (night) {   // ein paar Sterne
    uint32_t r = 12345;
    for (int i = 0; i < 40; i++) {
      r = r * 1103515245u + 12345u;
      tft.drawPixel((r >> 8) % SCR_W, (r >> 20) % (STRIP_Y - 4), TFT_WHITE);
    }
  }
  if (caption && caption[0]) {
    char buf[80];
    strlcpy(buf, caption, sizeof(buf) - 4);
    fitTextDE(tft, &FreeSansBold12pt7b, buf, SCR_W - 10);
    int w = textWidthDE(tft, &FreeSansBold12pt7b, buf);
    drawTextDE(tft, &FreeSansBold12pt7b, buf, (SCR_W - w) / 2, 46, cCaption);
  }

  // Sprite für den Streifen. Reicht der RAM nicht, in 2 oder 4 Teilen zeichnen.
  TFT_eSprite spr(&tft);
  int parts = 1;
  while (parts <= 4 && !spr.createSprite(SCR_W, STRIP_H / parts)) parts *= 2;
  if (parts > 4) {
    Serial.println("[ANIM] Kein RAM fuer Sprite - Animation uebersprungen");
    return;
  }
  const int partH = STRIP_H / parts;
  // Sänger-Bereich: 16 Bit, sonst 8 Bit, sonst ohne Sänger
  TFT_eSprite sing(&tft);
  bool singOk = sing.createSprite(SING_W, SING_H) != nullptr;
  if (!singOk) { sing.setColorDepth(8); singOk = sing.createSprite(SING_W, SING_H) != nullptr; }
  if (!singOk) Serial.println("[ANIM] Kein RAM fuer Saenger - ohne Saenger");
  Serial.printf("[ANIM] Start %s: %d Waggons + Triebkopf, Laenge %d px, Sprite in %d Teil(en), "
                "Heap frei %u\n", leftToRight ? "links->rechts" : "rechts->links", nSeg,
                trainLen, parts, ESP.getFreeHeap());
  for (int i = 0; i < nSeg; i++) Serial.printf("       Wagen %d: \"%s\"\n", i + 1, segText[i]);

  // Zeitbasierte Bewegung: komplett rein und auf der anderen Seite wieder raus
  const uint32_t t0 = millis();
  const float dist = (float)(SCR_W + trainLen);
  uint32_t frame = 0;
  for (;;) {
    uint32_t t = millis() - t0;
    if (t > ANIM_DURATION_MS) break;
    float pos = dist * t / ANIM_DURATION_MS;
    int trainX = leftToRight ? -trainLen + (int)pos : SCR_W - (int)pos;
    float ang = (leftToRight ? pos : -pos) / WHEEL_R;   // Raddrehung passend zur Richtung
    for (int p = 0; p < parts; p++) {
      int yo = p * partH;
      renderStrip(spr, trainX, yo, ang, frame);
      spr.pushSprite(0, STRIP_Y + yo);
    }
    if (singOk) {
      renderSinger(sing, t, night);
      sing.pushSprite(SING_X, SING_Y);
    }
    frame++;
    yield();
  }
  spr.deleteSprite();
  if (singOk) sing.deleteSprite();
  Serial.printf("[ANIM] Ende: %u Frames in %u ms (%.1f fps)\n", frame, ANIM_DURATION_MS,
                frame * 1000.0f / ANIM_DURATION_MS);
}
