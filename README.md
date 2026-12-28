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
**Deine eigene Station** stellst du ganz ohne Programmieren am Handy ein, und die Firmware
spielst du direkt im Browser auf. 👉 [Einrichten in 3 Schritten](#einrichten)

---

## ✨ Funktionen

| | Funktion | Details |
|---|---|---|
| 🕐 | **Live-Abfahrten** | MVG-API wie auf mvg.de, Abfrage alle 30 s, Verspätungen in Rot |
| ↔️ | **Beide Richtungen** | oben 3 Züge in die eine Richtung (groß), unten 2 in die Gegenrichtung |
| 🗺️ | **Jede MVV-Station** | Station, Richtungen und Text im Handy-Portal einstellen, ohne Programmieren |
| 🚆 | **Zug-Animation** | fährt ein Zug ab, rollt eine S-Bahn in Fahrtrichtung durchs Bild, mit deinem Text auf den Waggons |
| ⚠️ | **Störungen** | Störungsmeldungen laufen als Laufband in der Fußzeile |
| 🔍 | **Großansicht** | Tipp auf die Kopfzeile: „Nächster Zug in X min“ |
| 🌙 | **Nachtmodus** | 22–6 Uhr gedimmt, standardmäßig ohne Animation |
| 📶 | **Mehrere WLANs** | bis zu 5 WLANs gespeichert, das stärkste gewinnt. Passwörter bleiben nur im Gerät |
| 🌐 | **Installation im Browser** | Firmware per Klick aufspielen, keine Software nötig |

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
| [`docs/flash/`](docs/flash/) | **Browser-Installer** (fertige Firmware + Installationsseite) |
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
├── docs/
│   ├── flash/                  Browser-Installer (ESP Web Tools + traincatcher.bin)
│   └── images/
└── firmware/
    ├── platformio.ini          Board, Display-Pins, Bibliotheken
    ├── include/config.h        alle Einstellungen
    ├── src/
    │   ├── main.cpp            Ablauf, Touch, WLAN-Einrichtung
    │   ├── api.cpp             Abruf + Auswertung der Abfahrten
    │   ├── display.cpp         Abfahrtsanzeige
    │   ├── animation.cpp       Zug-Animation
    │   ├── settings.cpp        Einstellungen aus dem Portal (NVS)
    │   ├── wifilist.cpp        gespeicherte WLANs
    │   └── *_art.h             Pixel-Art (generiert)
    └── tools/                  Pixel-Art-Generatoren, make_webflash.sh
```

</details>

---

<a id="einrichten"></a>

## 🚀 Einrichten in 3 Schritten

Du brauchst **keine Programmierkenntnisse**. Es reichen ein Computer mit Chrome oder Edge,
ein USB-Datenkabel und ein Handy.

| Schritt | Was | Dauer |
|:---:|---|---|
| 1 | [Firmware aufspielen](#firmware) (im Browser) | 2 min |
| 2 | [WLAN & Station einrichten](#wlan-einrichten) (mit dem Handy) | 3 min |
| 3 | [Gehäuse drucken & zusammenbauen](#druck) | je nach Drucker |

<a id="firmware"></a>

### 1. Firmware aufspielen

#### Variante A: im Browser (empfohlen)

1. **[👉 Installationsseite öffnen](https://mapeit04.github.io/traincatcher/flash/)**, am Computer in **Chrome** oder **Edge**
2. Das Display per **USB-Datenkabel** anschließen
3. **Installieren** klicken → Anschluss wählen (meist `USB-Serial CH340`) → **Install**
4. Nach ca. 1 Minute startet das Display neu und zeigt *„WLAN einrichten“*

> [!TIP]
> **Kein Anschluss zu sehen?** Manche USB-Kabel können nur laden, dann ein anderes probieren.
> Unter Windows/macOS fehlt manchmal der [CH340-Treiber](https://www.wch-ic.com/downloads/CH341SER_EXE.html).
> Unter Linux muss dein Benutzer in der Gruppe `dialout` sein (`sudo usermod -aG dialout $USER`, danach neu anmelden).

#### Variante B: selbst bauen mit PlatformIO

Für alle, die am Code etwas ändern wollen:

1. [VS Code](https://code.visualstudio.com/) + Erweiterung **PlatformIO IDE** installieren
2. Repo klonen (oder als ZIP herunterladen) und den Ordner **`firmware/`** in VS Code öffnen
3. Display anschließen und unten in der Statusleiste auf **→ (Upload)** klicken, oder im Terminal:
   ```bash
   cd firmware
   pio run -t upload        # bauen + flashen
   pio device monitor       # Log mit 115200 Baud
   ```

<a id="wlan-einrichten"></a>

### 2. WLAN & Station einrichten

Beim ersten Start (oder wenn kein bekanntes WLAN in Reichweite ist) öffnet der Traincatcher
ein eigenes **Einrichtungs-WLAN**:

1. Am Handy das WLAN **`Traincatcher-Setup`** wählen (offen, ohne Passwort)
2. Die Einrichtungsseite öffnet sich von selbst. Falls nicht, im Browser **`192.168.4.1`** aufrufen
3. **Configure WiFi** tippen → dein WLAN aus der Liste wählen → **Passwort** eingeben
4. Darunter **Station und Richtungen** eintragen (siehe Tabelle) → **Save**
5. Das Display verbindet sich, sucht die Station und zeigt nach wenigen Sekunden die Abfahrten. 🎉

| Feld im Portal | Bedeutung | Beispiel |
|---|---|---|
| **Station** | Name der Haltestelle, so wie auf mvg.de. Die ID wird automatisch gesucht | `Pasing` |
| **Anzeigename** | Text oben links. Leer lassen = Name aus der Suche | `Pasing` |
| **Oberer Block → Überschrift** | Richtung, die groß angezeigt wird (3 Züge) | `Innenstadt` |
| **Oberer Block → Ziele** | Endhaltestellen in diese Richtung, kommagetrennt. Ein Teilwort reicht | `Ostbahnhof, Erding, Flughafen` |
| **Oberer Block → Gleis** | Gleis dieser Richtung, `0` = egal | `5` |
| **Unterer Block → …** | dasselbe für die Gegenrichtung (2 Züge) | `Herrsching, Gilching` / `8` |
| **Text auf dem Zug** | Botschaft auf den Waggons. Ein `♥` wird zum roten Pixel-Herz | `Gute Fahrt ♥` |

> [!NOTE]
> **So werden die Züge sortiert:** Enthält das Ziel ein Wort aus *Unterer Block → Ziele*, kommt der Zug nach unten.
> Enthält es ein Wort aus *Oberer Block → Ziele*, kommt er nach oben. Bei allen anderen entscheidet das Gleis:
> Gleis vom unteren Block → unten, sonst oben. Es reicht also oft schon, nur die Gleise einzutragen.
> Die Gleise stehen auf [mvg.de](https://www.mvg.de/) bei den Abfahrten deiner Station.

#### Später etwas ändern

| Aktion | So geht's |
|---|---|
| ⚙️ **Station, Richtungen oder Text ändern** | **3 s aufs Display drücken und loslassen** → am Handy mit `Traincatcher-Setup` verbinden → **Setup** → ändern → **Save**. Das WLAN bleibt dabei verbunden |
| 📶 **Weiteres WLAN hinzufügen** (z. B. zweite Wohnung) | wie oben, dann **Configure WiFi**. Bis zu 5 WLANs werden gespeichert, das stärkste in Reichweite gewinnt |
| 🔄 **Alles zurücksetzen** | **10 s aufs Display drücken**. WLANs und Einstellungen werden gelöscht, das Gerät startet neu |
| 🔍 **Ansicht wechseln** | kurz auf die Kopfzeile tippen (Liste ↔ „Nächster Zug in X min“) |
| 🚆 **Animation testen** | kurz auf den Rest des Displays tippen |

> [!IMPORTANT]
> **Dein WLAN-Passwort bleibt privat.** Es wird nur im Flash-Speicher (NVS) des ESP32 abgelegt und
> steht **nie im Code oder im Repo**. Wer das Repo forkt, die Firmware baut oder teilt, verteilt damit keine
> Zugangsdaten. Vor dem Weitergeben des Geräts: 10 s drücken = alles löschen.

<details>
<summary><b>WLAN ohne Handy per USB eintragen</b></summary>

In den ersten 2,5 Sekunden nach einem Reset diese Zeile über die serielle Schnittstelle senden
(z. B. mit `pio device monitor`, SSID und Passwort durch ein **Tab** getrennt):

```
WIFI <SSID>	<Passwort>
```

Mehrere Zeilen für mehrere WLANs sind möglich.

</details>

---

<a id="eigene-station"></a>

## 🗺️ Eigene Station & eigenes Netz

### Station im MVV (München & Umland)

Geht komplett **im Portal**, siehe [WLAN & Station einrichten](#wlan-einrichten). Statt des Namens kannst du
im Feld *Station* auch direkt die `globalId` eintragen (z. B. `de:09162:10`). Die findest du so:

```
https://www.mvg.de/api/bgw-pt/v3/locations?query=Pasing&locationTypes=STATION
```

> [!TIP]
> Im seriellen Log (`pio device monitor`) erscheint jedes Ziel, das in keiner Liste steht, als
> `[API] UNBEKANNTES Ziel: '...' (Gleis N)`. So siehst du schnell, was in den Listen noch fehlt.

### Fortgeschritten: in `config.h`

Ein paar Dinge stellt man im Code ein, in [`firmware/include/config.h`](firmware/include/config.h):

| Was | Wo |
|---|---|
| **Standardwerte** beim ersten Start (Station, Richtungen, Text) | `LOVE_TEXT` (Zeile 16) und `DEFAULT_*` (Zeile 23–36) |
| **U-Bahn / Tram / Bus** statt S-Bahn | `API_TRANSPORT` (Zeile 43): `SBAHN`, `UBAHN`, `TRAM`, `BUS`, `BAHN`, mehrere mit Komma |
| Anzahl Züge oben / unten | `ROWS_IN` / `ROWS_OUT` (Zeile 50/51) |
| Name des Einrichtungs-WLANs | `WIFI_AP_NAME` (Zeile 56) |
| Nachtmodus & Helligkeit | ab `NIGHT_START_HOUR` (Zeile 72) |

### Anderes Bahnnetz (DB, VVS, VRR, …)

Hier muss nur **eine Funktion** getauscht werden. Anzeige und Animation bleiben gleich, denn sie
arbeiten nur mit der Struktur `Departure` aus [`src/api.h`](firmware/src/api.h):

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
2. In [`src/api.cpp`](firmware/src/api.cpp) in `fetchOnce()` (ab Zeile 116)
   - die **URL** zusammenbauen (Zeile 133),
   - im **JSON-Filter** die Feldnamen deiner API eintragen (Zeile 154, spart RAM),
   - in der Schleife (ab Zeile 182) die Felder deiner API auf `Departure` abbilden.
   `dep.outbound = classifyOutbound(dest, platform);` kannst du einfach übernehmen.
3. Die Stationssuche `resolveStation()` anpassen oder im Portal direkt die ID deiner Station eintragen.
4. Störungsmeldungen fürs Laufband in `tmp.ticker` schreiben (optional).

Richtungen, Portal, Anzeige, Animation und Nachtmodus funktionieren dann wie gehabt.
Ein Pull Request für dein Netz ist herzlich willkommen! 🙌

---

<a id="druck"></a>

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
- Browser-Installer mit [ESP Web Tools](https://esphome.github.io/esp-web-tools/). Nach Code-Änderungen neu erzeugen mit `firmware/tools/make_webflash.sh`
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
