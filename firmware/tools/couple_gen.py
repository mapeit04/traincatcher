import os
_HERE = os.path.dirname(os.path.abspath(__file__))
# Erzeugt die Pixel-Art (Blick nach rechts = Fahrtrichtung) als Zeichenraster
W, H = 26, 12
def blank(): return [['.'] * W for _ in range(H)]
def put(g, r, c0, s):
    for i, ch in enumerate(s):
        if ch != ' ': g[r][c0 + i] = ch
def base():
    g = blank()
    # --- Junge (vorne, rechts): Locken H/C, Haut S, Auge E, Wange R, Mund M, Shirt B, Jeans P, Schuh K
    put(g, 0, 13, "C HC C")
    put(g, 1, 12, "CHCHHCHC")
    put(g, 2, 12, "HCHCHCSS")
    put(g, 3, 12, "CHCHSSES")
    put(g, 4, 12, "HCHSSRSS")
    put(g, 5, 13, "CHSSSMS")
    put(g, 6, 14, "BBBBB")
    put(g, 7, 13, "BBBBBBB")
    put(g, 8, 13, "BBBBBBB")
    put(g, 9, 13, "BBBBBBBSS")
    put(g, 10, 13, "PPPPPPPPPPPK")
    put(g, 11, 13, "PPPPPPPPPPKK")
    # --- Mädchen (hinten, links), umarmt ihn: Haare h/L, Shirt G, Rock D
    put(g, 2, 8, "hhLh")
    put(g, 3, 7, "hhLhhh")
    put(g, 4, 7, "hhhhSS")
    put(g, 5, 7, "hhhSES")
    put(g, 6, 7, "hhhSRS")
    put(g, 7, 8, "hhSS")
    put(g, 8, 6, "GGGGGGGGGGGGSS")   # Körper + Arm um seinen Bauch, Hand vorne
    put(g, 9, 6, "GGGGGGG")
    put(g, 10, 5, "DDDDDDDD")
    put(g, 11, 5, "DDDDDDDD")
    return g
# Wehende Haare nach hinten (zwei Wind-Phasen)
WAVE = {
 'A': [(2, 5, "hhh"), (3, 2, "hhLhh"), (4, 0, "hhhLhhh"), (5, 1, "hhhhLh"), (6, 3, "hhhh"), (7, 5, "hhh")],
 'B': [(2, 4, "hhhh"), (3, 1, "hLhhhh"), (4, 2, "hhhhh"), (5, 0, "hhhLhhh"), (6, 2, "hhLhh"), (7, 6, "hh")],
}
frames = {}
for k, w in WAVE.items():
    g = base()
    for r, c, s in w: put(g, r, c, s)
    frames[k] = [''.join(row) for row in g]

out = ['// Automatisch erzeugt (scratchpad/fig/gen.py) – Pixel-Art "Pärchen auf dem Dach"',
       '// Blick nach rechts (Fahrtrichtung). Farbcodes siehe animation.cpp', '#pragma once',
       f'constexpr int COUPLE_W = {W}, COUPLE_H = {H};']
for k, rows in frames.items():
    out.append(f'static const char *const COUPLE_{k}[COUPLE_H] = {{')
    out += [f'    "{r}",' for r in rows]
    out.append('};')
open(os.path.join(_HERE, '..', 'src', 'couple_art.h'), 'w').write('\n'.join(out) + '\n')

# Vorschau als PNG (Skala 2 wie auf dem Display, dann x6 vergrößert), auf Wagendach
from PIL import Image
COL = {'H': (70,40,20), 'C': (115,70,35), 'h': (125,72,38), 'L': (170,110,60), 'S': (242,200,165),
       'E': (30,20,20), 'R': (240,130,130), 'M': (170,50,60), 'B': (40,95,190), 'P': (40,50,95),
       'K': (25,25,25), 'G': (230,90,140), 'D': (150,30,60)}
img = Image.new('RGB', (2 * (W * 2 + 20), 40), (120, 175, 230))
for i, k in enumerate(frames):
    ox = i * (W * 2 + 20) + 10
    for y in range(28, 40):
        for x in range(ox - 10, ox + W * 2 + 10): img.putpixel((x, y), (245, 245, 242) if y > 31 else (150, 155, 160))
    for r, row in enumerate(frames[k]):
        for c, ch in enumerate(row):
            if ch in COL:
                for dy in range(2):
                    for dx in range(2): img.putpixel((ox + c * 2 + dx, 4 + r * 2 + dy), COL[ch])
img.resize((img.width * 6, img.height * 6), Image.NEAREST).save(os.path.join(_HERE, '..', '..', 'docs', 'images', 'couple_preview.png'))
print('\n'.join(frames['A']))
