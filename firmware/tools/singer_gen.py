import os
_HERE = os.path.dirname(os.path.abspath(__file__))
# Erzeugt den dünnen Sänger (Blick nach links, singt ins Mikro) -> src/singer_art.h + Vorschau
W, H = 16, 26
g = [['.'] * W for _ in range(H)]
def put(r, c0, s):
    for i, ch in enumerate(s):
        if ch != ' ': g[r][c0 + i] = ch
X = 3   # Versatz, damit links Platz fürs Mikro bleibt
# Kopf + lange blonde Haare (Y hell, y Schatten), Gesicht links
put(0, X + 3, "YYYY")
put(1, X + 2, "YYYYYY")
put(2, X + 1, "YYYYYYYY")
put(3, X + 1, "SSYYYYYYY")
put(4, X + 0, "SESSYYYYYy")
put(5, X - 1, "SSSSSYYYYYy")
put(6, X + 0, "MSSSYYYYYy")      # M = Mund (offen beim Singen)
put(7, X + 1, "SSSYYYYYy")
put(8, X + 2, "SSYYYYYyy")
put(9, X + 2, "TTTTYYYyy")       # Haare fallen über den Rücken
put(10, X + 2, "TTTTTYYy")
put(11, X + 2, "TTTTTYy")
put(12, X + 2, "TTTTTy")
for r in range(13, 15): put(r, X + 2, "TTTT")
put(15, X + 2, "JJJJ")
for r in range(16, 24): put(r, X + 2, "JJ JJ")   # dünne Beine
put(24, X + 0, "KKKK KK")
put(25, X + 0, "KKKK KKK")
# Arm hält das Mikro vor den Mund
put(10, X + 1, "T")
put(9, X + 0, "S")
put(8, X - 1, "SS")
put(7, X - 2, "k")
put(6, X - 3, "gg")   # Mikrofonkopf
put(5, X - 3, "gg")
rows = [''.join(r) for r in g]
out = ['// Automatisch erzeugt (tools/singer_gen.py) – dünner Sänger mit Mikro, Blick nach links',
       '#pragma once', f'constexpr int SINGER_W = {W}, SINGER_H = {H};',
       'static const char *const SINGER[SINGER_H] = {'] + [f'    "{r}",' for r in rows] + ['};']
open(os.path.join(_HERE, '..', 'src', 'singer_art.h'), 'w').write('\n'.join(out) + '\n')
print('\n'.join(rows))
try:
    from PIL import Image
    COL = {'Y': (245, 215, 110), 'y': (205, 170, 70), 'S': (242, 200, 165), 'E': (30, 20, 20),
           'M': (120, 20, 30), 'T': (60, 160, 90), 'J': (50, 60, 110), 'K': (30, 30, 30),
           'g': (190, 190, 200), 'k': (40, 40, 45)}
    img = Image.new('RGB', (W * 2 + 8, H * 2 + 8), (70, 130, 60))
    for r, row in enumerate(rows):
        for c, ch in enumerate(row):
            if ch in COL:
                for d in range(4): img.putpixel((4 + c * 2 + d % 2, 4 + r * 2 + d // 2), COL[ch])
    img.resize((img.width * 6, img.height * 6), Image.NEAREST).save(os.path.join(_HERE, '..', '..', 'docs', 'images', 'singer_preview.png'))
except ImportError:
    pass
