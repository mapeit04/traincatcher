<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/mapeit04_logo_dark.svg">
    <img src="assets/mapeit04_logo_light.svg" alt="mapeit04" width="460">
  </picture>
</p>

<p align="center">
  <a href="https://de.linkedin.com/in/marc-adrian-pentia-98a07a389"><img src="https://img.shields.io/badge/linkedin-Marc%20Adrian%20Pentia-0A66C2?style=flat" alt="LinkedIn"></a>
  <a href="https://www.youtube.com/@marcpentia"><img src="https://img.shields.io/badge/youtube-%40marcpentia-FF0000?style=flat&logo=youtube&logoColor=white" alt="YouTube"></a>
  <a href="https://github.com/mapeit04/traincatcher/stargazers"><img src="https://img.shields.io/github/stars/mapeit04/traincatcher?style=flat&label=stars&color=00C9A7" alt="Stars"></a>
  <img src="https://img.shields.io/badge/ESP32-CYD-00C9A7?style=flat&logo=espressif&logoColor=white" alt="ESP32">
  <img src="https://img.shields.io/badge/FreeCAD-parametrisch-00C9A7?style=flat&logo=freecad&logoColor=white" alt="FreeCAD">
</p>

<hr>

<h1 align="center">🚆 Traincatcher</h1>

<p align="center">
  <img src="docs/images/traincatcher-foto-und-cad.jpg" alt="Traincatcher – Foto und FreeCAD-Modell" width="100%">
</p>

<h3 align="center">S-Bahn-Abfahrtsdisplay für den Nachttisch</h3>

Der Traincatcher zeigt live, wann die nächsten S-Bahnen fahren, und zwar in
**beide Richtungen** auf einen Blick. Sobald ein Zug abfährt, rollt eine
**Pixel-Art-S-Bahn** mit einer Liebesbotschaft über den Bildschirm. 💌

Entstanden ist er als Geschenk: ein ESP32-Board mit Touch-Display für
rund 15 € (das „Cheap Yellow Display“), eine eigene Firmware und ein
parametrisches 3D-gedrucktes Gehäuse aus FreeCAD.

Im Original zeigt er den Bahnhof **Gauting** (S6, München ↔ Starnberg/Tutzing).
Wie du **deine eigene Station** einträgst, steht unter
[🗺️ Eigene Station](#eigene-station).

---

## ✨ Funktionen

| | Funktion | Details |
|---|---|---|
| 🕐 | **Live-Abfahrten** | MVG-API wie auf mvg.de, Abfrage alle 30 s, Verspätungen in Rot |
| ↔️ | **Beide Richtungen** | oben 3 Züge Richtung München (groß), unten 2 Richtung Starnberg / Tutzing |
| 🚆 | **Zug-Animation** | fährt ein Zug ab, rollt eine S-Bahn in Fahrtrichtung durchs Bild, mit deinem Text auf den Waggons |
| ⚠️ | **Störungen** | Störungsmeldungen laufen als Laufband in der Fußzeile |
| 🔍 | **Großansicht** | Tipp auf die Kopfzeile: „Nächster Zug in X min“ |
| 🌙 | **Nachtmodus** | 22–6 Uhr gedimmt, standardmäßig ohne Animation |
| 📶 | **Mehrere WLANs** | bis zu 5 WLANs gespeichert, das stärkste gewinnt. Einrichtung per Handy-Portal oder USB |

<p align="center">
  <img src="docs/images/foto_abfahrten.jpg" alt="Abfahrtsliste beider Richtungen" width="32%">
  <img src="docs/images/foto_naechster_zug.jpg" alt="Großansicht: nächster Zug in 13 min" width="32%">
  <img src="docs/images/foto_animation.jpg" alt="Zug-Animation mit Sänger" width="32%">
</p>
<p align="center"><sub>Abfahrtsliste · Großansicht · Zug-Animation (auf der Wiese steht ein Sänger mit … Furzwolke 🎵💨)</sub></p>

---

## 🛒 Bauteile

| Anzahl | Teil | Hinweis |
|:---:|---|---|
| 1 | **ESP32-2432S028R „Cheap Yellow Display“**, Variante *CYD2USB* (ST7789) | 2,8″ 320 × 240 Touch-Display, ca. 10–15 € |
| 4 | Schraube **M3 × 6** | Platine auf die Abstandshalter der Frontplatte, schneidet selbst ins Gewinde |
| 4 | Schraube **M3 × 8** | Frontplatte von außen durch die Seitenwände, je 2 pro Seite |
| 1 | USB-Kabel + USB-Netzteil (5 V, ≥ 1 A) | Kabel geht rechts seitlich raus |
| ca. 50 g | PLA-Filament | im Bild: schwarz |

> [!NOTE]
> Das CYD gibt es in mehreren Varianten. Die Firmware ist für die Version mit
> **ST7789-Treiber** (Micro-USB **und** USB-C) eingestellt. Für die ältere
> ILI9341-Variante in [`firmware/platformio.ini`](firmware/platformio.ini)
> `-DST7789_DRIVER=1` durch `-DILI9341_2_DRIVER=1` ersetzen. Eventuell muss dann
> auch `TFT_INVERSION_OFF` / `TFT_RGB_ORDER` angepasst werden.

---

## 📁 Was liegt wo?

| Ordner | Inhalt |
|--------|--------|
| [`firmware/`](firmware/) | **PlatformIO-Projekt** für den ESP32 (Arduino) |
| [`firmware/include/config.h`](firmware/include/config.h) | **alle Einstellungen**: Station, Richtungen, Text, Nachtmodus |
| [`cad/`](cad/) | parametrisches **FreeCAD-Skript** + Modell |
| [`cad/stl/`](cad/stl/) | **druckfertige STLs** (in Drucklage) |
| [`docs/images/`](docs/images/) | Fotos & Renderings für das README |
| [`assets/`](assets/) | Logos |

<details>
<summary><b>Komplette Ordnerstruktur anzeigen</b></summary>

```
traincatcher/
├── assets/                     Logos (Dark/Light Mode)
├── cad/
│   ├── build_gehaeuse.py       parametrisches FreeCAD-Skript (alle Maße oben)
│   ├── Traincatcher.FCStd      FreeCAD-Modell mit Dummy-Platine
│   ├── fonts/                  Lobster (SIL OFL)
│   └── stl/
│       ├── Traincatcher_Gehaeuse.stl
│       └── Traincatcher_Front.stl
├── docs/images/
└── firmware/
    ├── platformio.ini          Board, Display-Pins, Bibliotheken
    ├── include/config.h        alle Einstellungen
    ├── src/
    │   ├── main.cpp            Ablauf, Touch, WLAN-Einrichtung
    │   ├── api.cpp             Abruf + Auswertung der Abfahrten
    │   ├── display.cpp         Abfahrtsanzeige
    │   ├── animation.cpp       Zug-Animation
    │   ├── wifilist.cpp        gespeicherte WLANs
    │   └── *_art.h             Pixel-Art (generiert)
    └── tools/                  Generatoren für die Pixel-Art
```

</details>

---

## 🚀 Loslegen

1. [PlatformIO](https://platformio.org/) installieren (z. B. als VS-Code-Erweiterung)
2. Repo klonen und **deine Station** in [`config.h`](firmware/include/config.h) eintragen ([Anleitung](#eigene-station))
3. CYD per USB anschließen und flashen:
   ```bash
   cd firmware
   pio run -t upload
   pio device monitor        # Log mit 115200 Baud
   ```
4. **WLAN einrichten:** Das Display öffnet das WLAN **„S-Bahn-Gauting“**.
   Mit dem Handy verbinden und dort dein Heim-WLAN eintragen. Fertig! 🎉

<details>
<summary><b>WLAN alternativ per USB eintragen</b></summary>

In den ersten Sekunden nach einem Reset diese Zeile über die serielle Schnittstelle senden
(SSID und Passwort durch ein **Tab** getrennt):

```
WIFI <SSID>	<Passwort>
```

Die Zugangsdaten landen nur im Flash (NVS) des ESP32, nie im Code.
Bis zu 5 WLANs werden gespeichert. **10 s auf das Display drücken** löscht alle.

</details>

---

<a id="eigene-station"></a>

## 🗺️ Eigene Station einrichten

Es wohnt ja nicht jeder in Gauting. 😄 Alles, was du für eine andere Station
brauchst, steht in **einer Datei**: [`firmware/include/config.h`](firmware/include/config.h).

### Variante A: andere Station im MVV (München & Umland)

**1. Station-ID suchen.** Einfach im Browser öffnen (Name am Ende anpassen):

```
https://www.mvg.de/api/bgw-pt/v3/locations?query=Pasing&locationTypes=STATION
```

In der Antwort steht die `globalId`, z. B. `"globalId": "de:09162:10"` für Pasing.

**2. In `config.h` eintragen:**

```cpp
#define STATION_GLOBAL_ID "de:09162:10"     // Zeile 20: deine globalId
#define STATION_NAME      "Pasing"          // Zeile 21: Name in der Kopfzeile
#define DIR_IN_NAME       "Innenstadt"      // Zeile 22: Überschrift oberer Block
#define DIR_OUT_NAME      "Herrsching"      // Zeile 23: Überschrift unterer Block
```

**3. Richtungen festlegen.** Die API sagt nicht direkt, in welche Richtung ein Zug fährt.
Der Traincatcher entscheidet das über das **Ziel** und notfalls über das **Gleis**:

```cpp
// Zeile 33: Ziele, die in den UNTEREN Block gehören (klein geschrieben, Teilwort reicht)
#define OUTBOUND_DESTS    { "herrsching", "gilching", "we\xC3\x9Fling" }
// Zeile 34: bekannte Ziele für den OBEREN Block (nur fürs Log, Rest landet automatisch oben)
#define INBOUND_KNOWN     { "m\xC3\xBCnchen", "ostbahnhof", ... }
// Zeile 37/38: Gleis je Richtung (für unbekannte Ziele)
#define PLATFORM_IN       3      // Beispielwerte, Gleise am Bahnhof nachschauen
#define PLATFORM_OUT      4
```

> [!TIP]
> Im seriellen Log (`pio device monitor`) erscheint jedes Ziel, das in keiner Liste steht, als
> `[API] UNBEKANNTES Ziel: '...' (Gleis N)`. So siehst du schnell, was noch fehlt.
> Umlaute als UTF-8-Escape schreiben: `ä = \xC3\xA4`, `ö = \xC3\xB6`, `ü = \xC3\xBC`, `ß = \xC3\x9F`.

**4. Feinschliff (optional):**

| Was | Wo |
|---|---|
| Anzahl Züge oben / unten | `ROWS_IN` / `ROWS_OUT` (Zeile 44/45) |
| Name des Einrichtungs-WLANs | `WIFI_AP_NAME` (Zeile 50) |
| Text auf dem Zug | `LOVE_TEXT` (Zeile 12), ein `♥` wird als rotes Pixel-Herz gezeichnet |
| Nachtmodus & Helligkeit | ab `NIGHT_START_HOUR` (Zeile 65) |
| **U-Bahn / Tram / Bus statt S-Bahn** | [`src/api.cpp`](firmware/src/api.cpp): `transportTypes=SBAHN` (Zeile 90) z. B. auf `UBAHN`, `TRAM` oder `BUS` ändern und den Filter `if (label[0] != 'S')` (Zeile 153) anpassen oder entfernen |

### Variante B: anderes Bahnnetz (DB, VVS, VRR, …)

Hier muss nur **eine Funktion** getauscht werden. Die Anzeige und die Animation
bleiben gleich, denn sie arbeiten nur mit der Struktur `Departure` aus
[`src/api.h`](firmware/src/api.h):

```cpp
struct Departure {
  char     label[6];        // Linie, z. B. "S1"
  char     dest[40];        // Ziel (UTF-8)
  char     note[64];        // Zusatzmeldung (optional)
  int64_t  plannedSec;      // geplante Abfahrt (Unix-Zeit in s)
  int64_t  realtimeSec;     // Prognose (Unix-Zeit in s)
  int16_t  delayMin;        // Verspätung in min
  bool     cancelled;       // Ausfall
  bool     outbound;        // true = unterer Block
  int8_t   platform;        // Gleis
  uint32_t key;             // eindeutige ID der Fahrt
};
```

So gehst du vor:

1. `API_HOST_URL` in `config.h` auf die Abfahrts-API deines Verkehrsverbunds setzen.
   Sie sollte JSON liefern, z. B. eine EFA- oder HAFAS-basierte Schnittstelle.
2. In [`src/api.cpp`](firmware/src/api.cpp) in `fetchOnce()` (ab Zeile 76)
   - die **URL** zusammenbauen (Zeile 89/90),
   - im **JSON-Filter** die Feldnamen deiner API eintragen (spart RAM),
   - in der Schleife die Felder deiner API auf `Departure` abbilden.
3. Störungsmeldungen für das Laufband in `tmp.ticker` schreiben (optional).

Alles andere, also Richtungs-Erkennung, Anzeige, Animation und Nachtmodus, funktioniert dann wie gehabt.

---

## 🧊 3D-Druck & CAD

<p align="center">
  <img src="docs/images/render_explosion.png" alt="Explosionsansicht" width="32%">
  <img src="docs/images/render_seite_usb.png" alt="Seite mit USB-Aussparung" width="32%">
  <img src="docs/images/render_hinten.png" alt="Rückseite mit Lüftungsschlitzen" width="32%">
</p>

- **Ansehen:** Auf [`Traincatcher_Gehaeuse.stl`](cad/stl/Traincatcher_Gehaeuse.stl) oder
  [`Traincatcher_Front.stl`](cad/stl/Traincatcher_Front.stl) klicken. GitHub zeigt das Modell in 3D an.
- **Drucken:** Beide STLs liegen schon in Drucklage. Das Gehäuse steht auf dem Boden,
  die Frontplatte liegt mit der Sichtseite nach unten. Schriftzug und Herz sind 0,8 mm tief eingraviert.
  Gedruckt auf einem **Bambu Lab A1 mini** in PLA.
- **Maße:** 104 × 81 × 86 mm (B × T × H), Front 20° nach hinten geneigt.
- **Zusammenbau:** Platine mit 4 × M3×6 auf die Frontplatte schrauben, USB-Kabel einstecken,
  Front ins Gehäuse schieben (das Kabel läuft durch die U-Aussparung rechts), mit 4 × M3×8 von der Seite verschrauben.

### Gehäuse anpassen

Das komplette Gehäuse entsteht aus [`cad/build_gehaeuse.py`](cad/build_gehaeuse.py).
Alle Maße stehen oben im Skript, z. B. ein **eigener Schriftzug**:

```python
TEXT = "Annas Traincatcher"     # Gravur auf der Front
ALPHA = 70.0                    # Neigung der Front (90 = senkrecht)
```

Neu erzeugen in der FreeCAD-Python-Konsole (getestet mit FreeCAD 1.1):

```python
p = "/pfad/zu/traincatcher/cad/build_gehaeuse.py"
exec(open(p).read(), {"__file__": p})
```

oder ohne Oberfläche: `cd cad && freecadcmd -c 'p="build_gehaeuse.py"; exec(open(p).read(), {"__file__": p})'`

Das Skript baut `Traincatcher.FCStd` und beide STLs neu und prüft dabei,
dass sich Front, Gehäuse und Platine nicht überschneiden.

---

## 🎨 Pixel-Art

<p align="center">
  <img src="docs/images/couple_preview.png" alt="Pixel-Pärchen auf dem Waggon" height="120">
  &nbsp;
  <img src="docs/images/singer_preview.png" alt="Sänger auf der Wiese" height="120">
</p>

Die Figuren sind als Zeichenraster in Python beschrieben:
[`couple_gen.py`](firmware/tools/couple_gen.py) und [`singer_gen.py`](firmware/tools/singer_gen.py)
erzeugen daraus `src/couple_art.h` / `src/singer_art.h` und die Vorschaubilder (benötigt Pillow).
Eigene Figuren? Raster ändern, Skript ausführen, neu flashen.

---

## 🛠️ Technik

- **ESP32-2432S028R** (CYD2USB): ESP32-WROOM, 2,8″ ST7789, XPT2046-Touch
- **PlatformIO** mit `espressif32@6.10.0` (Arduino-Core 2.0.17). Bewusst festgelegt, weil TFT_eSPI mit Core 3.x Probleme macht.
- Bibliotheken: [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI), [XPT2046_Touchscreen](https://github.com/PaulStoffregen/XPT2046_Touchscreen) (GitHub-Version, wegen eigenem SPI-Bus), [ArduinoJson](https://arduinojson.org/), [WiFiManager](https://github.com/tzapu/WiFiManager)
- Abruf in einem eigenen FreeRTOS-Task auf Core 0, damit die Anzeige auf Core 1 flüssig bleibt
- **FreeCAD 1.1**, Gehäuse komplett per Python-Skript

---

## ⚠️ Hinweise

- Die MVG-API ist **nicht offiziell dokumentiert** und kann sich jederzeit ändern.
  Dieses Projekt ist privat und steht in keiner Verbindung zur MVG oder zum MVV.
- Bitte das Abfrage-Intervall (`FETCH_INTERVAL_MS`) nicht unter 30 s setzen.

---

## 📄 Lizenz

[MIT](LICENSE). Die Schrift [Lobster](https://fonts.google.com/specimen/Lobster) steht unter der
SIL Open Font License 1.1, siehe [`cad/fonts/OFL-Lobster.txt`](cad/fonts/OFL-Lobster.txt).

Fragen, Ideen oder deine eigene Station gebaut? Einfach ein [Issue](../../issues) erstellen. 🚆
