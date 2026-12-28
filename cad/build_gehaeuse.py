# =====================================================================
#  Gehäuse "My personal Traincatcher" für das ESP32-2432S028 (CYD)
#  Liegendes Dreiecks-Prisma (Nachttisch), Front geneigt, abnehmbare
#  Frontplatte mit Display, eingravierter Schriftzug.
#
#  Ausführen in FreeCAD (Python-Konsole oder MCP):
#     p = "/pfad/zu/traincatcher/cad/build_gehaeuse.py"
#     exec(open(p).read(), {"__file__": p})
#  oder headless:  freecadcmd build_gehaeuse.py
#
#  Koordinaten: X = Länge (links->rechts von vorne gesehen), Y = Tiefe
#  (nach hinten), Z = Höhe. Die Front-Ebene geht durch die vordere Unterkante.
#  "s" = Abstand entlang der Front nach oben, "n" = senkrecht in die Front hinein.
# =====================================================================
import FreeCAD as App
import Part
import math
import os
from FreeCAD import Vector as V

HERE = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else os.getcwd()
STL_DIR = os.path.join(HERE, "stl")
os.makedirs(STL_DIR, exist_ok=True)

# ---------------------------------------------------------------------
# Parameter  (MESSEN = bitte am echten Board nachmessen)
# ---------------------------------------------------------------------
L       = 104.0   # Gesamtlänge
W       = 3.0     # Wandstärke Gehäuse
T       = 3.0     # Dicke Frontplatte
ALPHA   = 70.0    # Neigung Front gegen den Tisch (90 = senkrecht) -> 20° nach hinten
BETA    = 60.0    # Neigung Rückseite gegen den Tisch
CLR     = 0.25    # Spiel Frontplatte <-> Gehäuse

# Board (Herstellerzeichnung)
PCB_L, PCB_H, PCB_T = 86.0, 50.0, 1.6
HOLE_IN = 4.0     # Lochmitte vom Rand
S0      = 17.0    # Unterkante Platine, entlang der Front gemessen (darunter: Schriftzug)

# Display / Bauhöhen
E_STACK = 4.0     # MESSEN: Vorderseite Glas bis Vorderseite Platine
F_BACK  = 5.0     # MESSEN: höchstes Bauteil auf der Rückseite der Platine
AA_W, AA_H = 57.6, 43.2   # sichtbare Displayfläche (Datenblatt)
AA_X    = 11.2    # linker Platinenrand -> linker Rand des Leuchtbilds (korrigiert: Display 3 mm nach links)
AA_S    = 3.4     # MESSEN: unterer Platinenrand -> unterer Rand des Leuchtbilds
WIN_M   = 1.0     # Fensterrand zusätzlich rundum

# USB rechts (von vorne gesehen)
USB_G   = 25.0    # MESSEN: unterer Platinenrand -> Mitte USB-Buchse
USB_SLOT_W = 13.0 # Breite der Kabel-Aussparung (Stecker-Umspritzung)

# Schrauben M3 (selbstschneidend in Kunststoff)
R_CLEAR, R_PILOT = 1.7, 1.25
SO_R    = 3.0     # Abstandshalter-Radius
BLK_W, BLK_H, BLK_D = 5.0, 9.0, 7.0   # Schraubblöcke Frontplatte (X, s, n)

# Schriftzug
TEXT      = "My personal Traincatcher"
FONT      = HERE + "/fonts/Lobster-Regular.ttf"
TEXT_W    = 86.0  # Zielbreite
TEXT_D    = 0.8   # Gravurtiefe

# ---------------------------------------------------------------------
a, b = math.radians(ALPHA), math.radians(BETA)
g = math.pi - a - b                     # Winkel an der Spitze
x0 = (L - PCB_L) / 2.0                  # Platine links (wie v1; das Fenster sitzt dadurch 3 mm links der Mitte)
D_REQ = T + E_STACK + PCB_T + F_BACK + 1.5   # nötige Innentiefe an der Platinen-Oberkante

# Innere Spitze so hoch, dass an der Platinen-Oberkante genug Tiefe ist
s_ia = S0 + PCB_H + D_REQ / math.sin(g) + 1.0
s_oa = s_ia + W / math.sin(g)           # äußere Spitze
apex = (s_oa * math.cos(a), s_oa * math.sin(a))
B_y = apex[0] + apex[1] / math.tan(b)   # hintere Unterkante

def front_pt(s, n=0.0):
    """Punkt (y, z) auf der Front-Ebene bei s, um n nach innen versetzt."""
    return (s * math.cos(a) + n * math.sin(a), s * math.sin(a) - n * math.cos(a))

def cut_poly(wb):
    """Innenraum (YZ) mit Boden-/Rückwandstärke wb; vorne offen (über die Front hinaus)."""
    bi = B_y - wb / math.sin(b)                         # innere Rückwand-Linie (bei z=0)
    yi = math.tan(b) * bi / (math.tan(a) + math.tan(b)) # Schnitt mit Front-Linie
    p2 = (yi, yi * math.tan(a))
    p1 = (wb / math.tan(a), wb)
    p3 = (bi - wb / math.tan(b), wb)
    p1o = (p1[0] - 8, wb)
    p2o = (p2[0] - 8 * math.sin(a), p2[1] + 8 * math.cos(a))
    return [p1o, p2o, p2, p3]

def prism(poly, xa, xb):
    pts = [V(xa, y, z) for (y, z) in poly]
    w = Part.makePolygon(pts + [pts[0]])
    return Part.Face(w).extrude(V(xb - xa, 0, 0))

# Lokales Front-Koordinatensystem: X, Y = s (nach oben), Z = nach außen
PL_FRONT = App.Placement(V(0, 0, 0), App.Rotation(V(1, 0, 0), ALPHA))

def local_box(xa, xb, ya, yb, za, zb):
    bx = Part.makeBox(xb - xa, yb - ya, zb - za, V(xa, ya, za))
    bx.Placement = PL_FRONT.multiply(bx.Placement)
    return bx

def local_cyl_z(x, y, r, za, zb):
    c = Part.makeCylinder(r, zb - za, V(x, y, za), V(0, 0, 1))
    c.Placement = PL_FRONT.multiply(c.Placement)
    return c

def local_cyl_x(xa, xb, y, z, r):
    c = Part.makeCylinder(r, xb - xa, V(xa, y, z), V(1, 0, 0))
    c.Placement = PL_FRONT.multiply(c.Placement)
    return c

# ---------------------------------------------------------------------
# Gehäuse (Körper)
outer = prism([(0, 0), apex, (B_y, 0)], 0, L)
# untere Längskanten etwas abrunden
try:
    edges = [e for e in outer.Edges
             if abs(e.Vertexes[0].Point.z) < 1e-6 and abs(e.Vertexes[1].Point.z) < 1e-6
             and abs(e.Vertexes[0].Point.y - e.Vertexes[1].Point.y) < 1e-6]
    outer = outer.makeFillet(1.5, edges)
except Exception as ex:
    print("Fillet uebersprungen:", ex)

body = outer.cut(prism(cut_poly(W), W, L - W))

# Kabel-Aussparung rechts (U-förmig, nach vorne offen -> Front samt Kabel abnehmbar)
usb_s = S0 + USB_G
usb_depth = T + E_STACK + PCB_T + 9.0
body = body.cut(local_box(L - W - 1, L + 1, usb_s - USB_SLOT_W / 2, usb_s + USB_SLOT_W / 2,
                          -usb_depth, 3))

# Lüftungsschlitze oben in der Rückwand
H = apex[1]
for zv in (0.50 * H, 0.60 * H, 0.70 * H):
    yv = B_y - zv / math.tan(b)
    slot = Part.makeBox(46, 2.4, 14, V(L / 2 - 23, -1.2, -7))
    slot.Placement = App.Placement(V(0, yv, zv), App.Rotation(V(1, 0, 0), 180 - BETA))
    body = body.cut(slot)

# ---------------------------------------------------------------------
# Frontplatte (abnehmbar)
lid_xa, lid_xb = W + CLR, L - W - CLR
lid_region = prism(cut_poly(W + CLR), lid_xa, lid_xb)
plate = local_box(lid_xa, lid_xb, 0, s_oa + 5, -T, 0)
lid = plate.common(lid_region)

# Schraubblöcke an den Enden (Schrauben kommen von außen durch die Seitenwände)
yb_bot = (W + 0.4 + (T + BLK_D) * math.cos(a)) / math.sin(a) + BLK_H / 2 + 0.3
yb_top = S0 + 44.0
blocks = []
for yc in (yb_bot, yb_top):
    for (xa, xb) in ((lid_xa, lid_xa + BLK_W), (lid_xb - BLK_W, lid_xb)):
        blocks.append((xa, xb, yc))
        lid = lid.fuse(local_box(xa, xb, yc - BLK_H / 2, yc + BLK_H / 2, -T - BLK_D, -T + 0.01)
                       .common(lid_region))

# Abstandshalter für die Platine
holes = [(x0 + HOLE_IN, S0 + HOLE_IN), (x0 + PCB_L - HOLE_IN, S0 + HOLE_IN),
         (x0 + HOLE_IN, S0 + PCB_H - HOLE_IN), (x0 + PCB_L - HOLE_IN, S0 + PCB_H - HOLE_IN)]
for (hx, hy) in holes:
    lid = lid.fuse(local_cyl_z(hx, hy, SO_R, -T - E_STACK, -T + 0.01))
for (hx, hy) in holes:
    lid = lid.cut(local_cyl_z(hx, hy, R_PILOT, -T - E_STACK - 1, -1.0))

# Displayfenster mit Fase außen
wx0, wx1 = x0 + AA_X - WIN_M, x0 + AA_X + AA_W + WIN_M
wy0, wy1 = S0 + AA_S - WIN_M, S0 + AA_S + AA_H + WIN_M
win = Part.makeBox(wx1 - wx0, wy1 - wy0, T + 2, V(wx0, wy0, -T - 1))
ch = 1.0   # Fase
fr = Part.makeLoft([
    Part.makePolygon([V(wx0, wy0, -0.99 - ch), V(wx1, wy0, -0.99 - ch), V(wx1, wy1, -0.99 - ch),
                      V(wx0, wy1, -0.99 - ch), V(wx0, wy0, -0.99 - ch)]),
    Part.makePolygon([V(wx0 - ch - 1, wy0 - ch - 1, 0.01), V(wx1 + ch + 1, wy0 - ch - 1, 0.01),
                      V(wx1 + ch + 1, wy1 + ch + 1, 0.01), V(wx0 - ch - 1, wy1 + ch + 1, 0.01),
                      V(wx0 - ch - 1, wy0 - ch - 1, 0.01)])], True)
win = win.fuse(fr)
win.Placement = PL_FRONT.multiply(win.Placement)
lid = lid.cut(win)

# Schriftzug (eingraviert) unter dem Display
def text_faces(size):
    faces = []
    for ch_wires in Part.makeWireString(TEXT, FONT, size, 0):
        if ch_wires:
            faces.append(Part.makeFace(ch_wires, "Part::FaceMakerBullseye"))
    return Part.makeCompound(faces)

tf = text_faces(10.0)
tf = text_faces(10.0 * TEXT_W / tf.BoundBox.XLength)
bb = tf.BoundBox
s_lid_bot = (W + CLR) / math.sin(a)
text_cy = (s_lid_bot + S0) / 2.0
tf.translate(V(L / 2 - bb.Center.x, text_cy - bb.Center.y, 0.5))
txt = tf.extrude(V(0, 0, -(TEXT_D + 0.5)))
txt.Placement = PL_FRONT.multiply(txt.Placement)
lid = lid.cut(txt)
# Herz über dem Display (eingraviert)
HEART = 13.0   # Breite
hs = HEART / 12.2
hx, hy = (wx0 + wx1) / 2, S0 + PCB_H + (s_ia - S0 - PCB_H) * 0.45
heart = Part.makeCylinder(3.2 * hs, TEXT_D + 0.5, V(hx - 3 * hs, hy + 2 * hs, -TEXT_D))
heart = heart.fuse(Part.makeCylinder(3.2 * hs, TEXT_D + 0.5, V(hx + 3 * hs, hy + 2 * hs, -TEXT_D)))
tri = Part.Face(Part.makePolygon([V(hx - 6.1 * hs, hy + 1.0 * hs, -TEXT_D), V(hx + 6.1 * hs, hy + 1.0 * hs, -TEXT_D),
                                  V(hx, hy - 7.0 * hs, -TEXT_D), V(hx - 6.1 * hs, hy + 1.0 * hs, -TEXT_D)]))
heart = heart.fuse(tri.extrude(V(0, 0, TEXT_D + 0.5)))
heart.Placement = PL_FRONT.multiply(heart.Placement)
lid = lid.cut(heart)
lid = lid.removeSplitter() if hasattr(lid, "removeSplitter") else lid

# Schraublöcher Seitenwände -> Blöcke
for (xa, xb, yc) in blocks:
    zc = -T - BLK_D / 2
    left = xa < L / 2
    if left:
        body = body.cut(local_cyl_x(-1, W + 0.5, yc, zc, R_CLEAR))
        lid = lid.cut(local_cyl_x(W - 0.5, xb - 0.8, yc, zc, R_PILOT))
    else:
        body = body.cut(local_cyl_x(L - W - 0.5, L + 1, yc, zc, R_CLEAR))
        lid = lid.cut(local_cyl_x(xa + 0.8, L - W + 0.5, yc, zc, R_PILOT))

# ---------------------------------------------------------------------
# Dummy-Platine + Display zur Kontrolle (wird nicht exportiert)
pcb = local_box(x0, x0 + PCB_L, S0, S0 + PCB_H, -T - E_STACK - PCB_T, -T - E_STACK)
comp = local_box(x0 + 2, x0 + PCB_L - 2, S0 + 2, S0 + PCB_H - 2,
                 -T - E_STACK - PCB_T - F_BACK, -T - E_STACK - PCB_T)
glass = local_box(x0 + AA_X - 3, x0 + AA_X + AA_W + 3, S0 + AA_S - 2, S0 + AA_S + AA_H + 2,
                  -T - E_STACK + 0.3, -T)

# ---------------------------------------------------------------------
# Kontrollen
interf = body.common(lid).Volume
interf_pcb = body.common(pcb.fuse(comp)).Volume + lid.common(pcb.fuse(comp)).Volume
print("Abmessungen: L=%.1f  Tiefe=%.1f  Hoehe=%.1f mm" % (L, B_y, apex[1]))
print("Front-Laenge s=%.1f, Neigung %.0f Grad nach hinten" % (s_oa, 90 - ALPHA))
print("Ueberschneidung Gehaeuse/Front: %.3f mm3, mit Platine: %.3f mm3" % (interf, interf_pcb))
print("Volumen Gehaeuse %.1f cm3, Front %.1f cm3" % (body.Volume / 1000, lid.Volume / 1000))

# ---------------------------------------------------------------------
# Dokument
NAME = "Traincatcher"
if NAME in App.listDocuments():
    App.closeDocument(NAME)
doc = App.newDocument(NAME)
def add(name, shape, color, transp=0):
    o = doc.addObject("Part::Feature", name)
    o.Shape = shape
    if App.GuiUp:
        o.ViewObject.ShapeColor = color
        o.ViewObject.Transparency = transp
    return o
add("Gehaeuse", body, (0.93, 0.93, 0.95))
add("Front", lid, (0.85, 0.15, 0.20))
add("Platine_Dummy", pcb, (0.2, 0.6, 0.2), 60)
add("Bauteile_Dummy", comp, (0.3, 0.3, 0.3), 70)
add("Display_Dummy", glass, (0.1, 0.1, 0.15), 30)
doc.recompute()
doc.saveAs(HERE + "/Traincatcher.FCStd")

# Export in Druck-Lage: Gehäuse auf dem Boden, Front mit Außenseite nach unten
import Mesh
lid_print = lid.copy()
lid_print.Placement = PL_FRONT.inverse().multiply(lid_print.Placement)
lid_print.rotate(V(0, 0, 0), V(1, 0, 0), 180)
Mesh.export([add("Front_Drucklage", lid_print, (0.85, 0.15, 0.2))], STL_DIR + "/Traincatcher_Front.stl")
doc.getObject("Front_Drucklage").Visibility = False
Mesh.export([doc.getObject("Gehaeuse")], STL_DIR + "/Traincatcher_Gehaeuse.stl")
doc.recompute()
doc.save()
print("Exportiert nach", STL_DIR)
