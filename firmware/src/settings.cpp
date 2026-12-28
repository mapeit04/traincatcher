#include "settings.h"
#include "config.h"
#include <Preferences.h>

Settings cfg;

static const char *NS = "tc";   // NVS-Namensraum

void lowerDE(const char *in, char *out, size_t n) {
  size_t i = 0;
  for (; in[i] && i < n - 1; i++) {
    uint8_t c = in[i];
    if (i > 0 && (uint8_t)in[i - 1] == 0xC3 && c >= 0x80 && c <= 0x9E) c += 0x20;
    else c = tolower(c);
    out[i] = (char)c;
  }
  out[i] = 0;
}

// "a, b ,c" -> Tokens (getrimmt, klein geschrieben)
static uint8_t splitList(const char *src, char tok[][28], uint8_t maxTok) {
  uint8_t n = 0;
  const char *p = src;
  while (*p && n < maxTok) {
    while (*p == ' ' || *p == ',' || *p == ';') p++;
    if (!*p) break;
    const char *e = p;
    while (*e && *e != ',' && *e != ';') e++;
    const char *end = e;
    while (end > p && end[-1] == ' ') end--;
    size_t len = min((size_t)(end - p), (size_t)27);
    char raw[28];
    memcpy(raw, p, len);
    raw[len] = 0;
    if (len) lowerDE(raw, tok[n++], 28);
    p = e;
  }
  return n;
}

void settingsParseLists() {
  cfg.nIn = splitList(cfg.inDests, cfg.inTok, SET_MAX_TOK);
  cfg.nOut = splitList(cfg.outDests, cfg.outTok, SET_MAX_TOK);
}

static void setDefaults() {
  strlcpy(cfg.station, DEFAULT_STATION, sizeof(cfg.station));
  strlcpy(cfg.globalId, DEFAULT_GLOBAL_ID, sizeof(cfg.globalId));
  strlcpy(cfg.stationName, DEFAULT_STATION_NAME, sizeof(cfg.stationName));
  strlcpy(cfg.dirIn, DEFAULT_DIR_IN_NAME, sizeof(cfg.dirIn));
  strlcpy(cfg.dirOut, DEFAULT_DIR_OUT_NAME, sizeof(cfg.dirOut));
  strlcpy(cfg.inDests, DEFAULT_IN_DESTS, sizeof(cfg.inDests));
  strlcpy(cfg.outDests, DEFAULT_OUT_DESTS, sizeof(cfg.outDests));
  cfg.platformIn = DEFAULT_PLATFORM_IN;
  cfg.platformOut = DEFAULT_PLATFORM_OUT;
  strlcpy(cfg.text, LOVE_TEXT, sizeof(cfg.text));
}

static void getStr(Preferences &p, const char *key, char *dst, size_t n) {
  if (p.isKey(key)) p.getString(key, dst, n);
}

void settingsLoad() {
  setDefaults();
  Preferences p;
  if (p.begin(NS, true)) {
    getStr(p, "st", cfg.station, sizeof(cfg.station));
    getStr(p, "gid", cfg.globalId, sizeof(cfg.globalId));
    getStr(p, "nm", cfg.stationName, sizeof(cfg.stationName));
    getStr(p, "di", cfg.dirIn, sizeof(cfg.dirIn));
    getStr(p, "do", cfg.dirOut, sizeof(cfg.dirOut));
    getStr(p, "li", cfg.inDests, sizeof(cfg.inDests));
    getStr(p, "lo", cfg.outDests, sizeof(cfg.outDests));
    getStr(p, "tx", cfg.text, sizeof(cfg.text));
    cfg.platformIn = p.getInt("pi", cfg.platformIn);
    cfg.platformOut = p.getInt("po", cfg.platformOut);
    p.end();
  }
  settingsParseLists();
}

void settingsSave() {
  Preferences p;
  if (!p.begin(NS, false)) return;
  p.putString("st", cfg.station);
  p.putString("gid", cfg.globalId);
  p.putString("nm", cfg.stationName);
  p.putString("di", cfg.dirIn);
  p.putString("do", cfg.dirOut);
  p.putString("li", cfg.inDests);
  p.putString("lo", cfg.outDests);
  p.putString("tx", cfg.text);
  p.putInt("pi", cfg.platformIn);
  p.putInt("po", cfg.platformOut);
  p.end();
  settingsParseLists();
}

void settingsReset() {
  Preferences p;
  if (p.begin(NS, false)) { p.clear(); p.end(); }
  setDefaults();
  settingsParseLists();
}

void settingsPrint() {
  Serial.printf("[CFG] Station '%s' (globalId '%s', Anzeige '%s')\n", cfg.station, cfg.globalId,
                cfg.stationName);
  Serial.printf("[CFG] oben:  '%s', Gleis %d, Ziele: %s\n", cfg.dirIn, cfg.platformIn, cfg.inDests);
  Serial.printf("[CFG] unten: '%s', Gleis %d, Ziele: %s\n", cfg.dirOut, cfg.platformOut,
                cfg.outDests);
  Serial.printf("[CFG] Text: '%s'\n", cfg.text);
}
