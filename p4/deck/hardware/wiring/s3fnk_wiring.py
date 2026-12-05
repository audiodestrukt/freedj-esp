# SPDX-FileCopyrightText: 2026 Dan Newcome
# SPDX-License-Identifier: CERN-OHL-S-2.0
"""s3fnk_wiring.py: the printable wiring sheet for the Freenove ESP32-S3 Display 2.8" deck
(p4/deck, build_s3fnk). Pins from main/board_s3_fnk0104.h; socket pin orders from Freenove's
2.8inch_ESP32-S3_Display_Schematic.pdf (P3 Expanded IO, P4 IIC).

    python3 s3fnk_wiring.py      # -> s3fnk_wiring.svg, s3fnk_wiring.pdf (US Letter, landscape)
"""
import os, shutil, subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 1056, 816                      # 11 x 8.5 in at 96 px/in

COL = {"3V3": "#d62728", "GND": "#222222", "SCL": "#e6b800", "SDA": "#1f77b4",
       "GPIO2": "#2ca02c", "GPIO14": "#ff7f0e", "GPIO21": "#9467bd"}
out = []
def el(s): out.append(s)
def line(pts, c, w=3.2):
    el(f'<polyline points="{" ".join(f"{x},{y}" for x, y in pts)}" fill="none" stroke="{c}" '
       f'stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"/>')
def dot(x, y, c): el(f'<circle cx="{x}" cy="{y}" r="5.5" fill="{c}"/>')
def text(x, y, s, size=15, anchor="start", weight="normal", c="#000"):
    el(f'<text x="{x}" y="{y}" font-family="DejaVu Sans, Arial, sans-serif" font-size="{size}" '
       f'text-anchor="{anchor}" font-weight="{weight}" fill="{c}">{s}</text>')
def box(x, y, w, h, fill="#f4f4f4", stroke="#000", sw=2, rx=6):
    el(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')

# ---- title
text(40, 48, "FREEDJ deck: Freenove ESP32-S3 Display 2.8\" (FNK0104AB) control wiring", 24, weight="bold")
text(40, 74, "Back of the board, 1.25 mm 4-pin sockets; pin 1 is marked on the silkscreen.", 14)
text(40, 94, "The expansion socket has NO power or ground pins: 3V3 and GND come from the I2C socket.", 14, weight="bold", c="#b00")

# ---- the board and its two sockets
box(30, 115, 250, 560, fill="#eef3fb", stroke="#3b5b92", sw=2.5, rx=10)
text(155, 136, "Freenove board (back)", 15, "middle", "bold", "#3b5b92")
X_PIN = 240                          # pin stubs end here
def socket(y0, name, pins, pitch=40):
    box(60, y0, 150, pitch * (len(pins) - 1) + 70, fill="#fff8d6")
    text(135, y0 + 20, name, 14, "middle", "bold")
    ys = []
    for i, (lab, net) in enumerate(pins):
        y = y0 + 45 + pitch * i
        text(72, y + 5, f"{i + 1}", 15, weight="bold")
        text(92, y + 5, lab, 15)
        if net:
            line([(210, y), (X_PIN, y)], COL[net])
        else:
            line([(210, y), (X_PIN, y)], "#bbbbbb", 2)
        ys.append(y)
    return ys
p4 = socket(160, "I2C socket (P4)", [("3V3", "3V3"), ("GND", "GND"), ("SCL", "SCL"), ("SDA", "SDA")])
p3 = socket(410, "Expansion (P3)", [("GPIO2", "GPIO2"), ("GPIO3", None), ("GPIO14", "GPIO14"), ("GPIO21", "GPIO21")], 52)
text(362, p3[1] + 5, "optional: TP4054 CHRG (charge light)", 12, c="#888")
text(155, 650, "Speaker, battery: own sockets", 12, "middle")

R3, RG = 320, 350                    # the 3V3 and GND rails (a splice or a strip of header)
y3, yg, yscl, ysda = p4
y2, _, y14, y21 = p3

# ---- AS5600 jog board, terminals level with the I2C pins
AX = 560
ay = {"VCC": y3, "GND": yg, "SCL": yscl, "SDA": ysda, "DIR": ysda + 40}
box(AX, y3 - 35, 170, ay["DIR"] - y3 + 60, fill="#e9f6ea")
text(AX + 85, y3 - 12, "AS5600 jog board", 15, "middle", "bold")
for k, y in ay.items():
    text(AX + 14, y + 5, k, 14, weight="bold")
text(AX + 160, ay["DIR"] + 5, "I2C 0x36", 12, "end", c="#444")

# ---- pitch pot: wiper level with GPIO2
PX = 620
ptop, pbot = y2 - 40, y2 + 40
# ---- buttons, level with their GPIOs; the other legs join a GND return at BX
BX = 790

# 3V3 rail: P4 pin 1 -> AS5600 VCC, pot top
line([(X_PIN, y3), (AX, y3)], COL["3V3"])
line([(R3, y3), (R3, ptop), (PX, ptop), (PX, ptop + 12)], COL["3V3"])
dot(R3, y3, COL["3V3"])
# GND rail: P4 pin 2 -> AS5600 GND, DIR, pot bottom, button return
YB = 712
line([(X_PIN, yg), (AX, yg)], COL["GND"])
line([(RG, yg), (RG, YB), (BX, YB), (BX, y14)], COL["GND"])
dot(RG, yg, COL["GND"])
line([(AX, ay["DIR"]), (RG, ay["DIR"])], COL["GND"]); dot(RG, ay["DIR"], COL["GND"])
line([(PX, pbot - 12), (PX, pbot), (RG, pbot)], COL["GND"]); dot(RG, pbot, COL["GND"])
# SCL / SDA straight across
line([(X_PIN, yscl), (AX, yscl)], COL["SCL"])
line([(X_PIN, ysda), (AX, ysda)], COL["SDA"])

# pot body: a zigzag resistor, wiper arrow from GPIO2
zz = [(PX, ptop + 12)]
n = 8
for i in range(n):
    zz.append((PX + (12 if i % 2 == 0 else -12), ptop + 12 + (i + 0.5) * (pbot - ptop - 24) / n))
zz.append((PX, pbot - 12))
line(zz, "#000", 2.4)
line([(X_PIN, y2), (PX - 22, y2)], COL["GPIO2"])
el(f'<polygon points="{PX - 14},{y2} {PX - 28},{y2 - 7} {PX - 28},{y2 + 7}" fill="{COL["GPIO2"]}"/>')
text(PX + 26, y2 - 8, "Pitch pot", 15, weight="bold")
text(PX + 26, y2 + 12, "10 k linear", 13)
text(PX + 26, ptop + 14, "end A: 3V3", 12, c="#444")
text(PX + 26, pbot - 2, "end B: GND", 12, c="#444")

# buttons: GPIO -> left leg, right leg -> GND return
def button(y, net, name):
    lx, rx = 690, 750
    line([(X_PIN, y), (lx, y)], COL[net])
    dot(lx, y, "#000"); dot(rx, y, "#000")
    line([(lx, y - 14), (rx, y - 14)], "#000", 2.4)               # the plunger bar
    line([((lx + rx) / 2, y - 14), ((lx + rx) / 2, y - 26)], "#000", 2.4)
    line([(rx, y), (BX, y)], COL["GND"])
    text(lx - 14, y - 10, name, 15, "end", "bold")
button(y14, "GPIO14", "PLAY")
button(y21, "GPIO21", "CUE")
dot(BX, y21, COL["GND"])
text(BX - 8, YB - 8, "GND return", 12, "end", c="#444")

# ---- right column: wire list and notes
TX = 820
text(TX, 130, "Wire list", 17, weight="bold")
rows = [("3V3", "P4-1", "AS5600 VCC, pot end A"),
        ("GND", "P4-2", "AS5600 GND + DIR, pot end B,"),
        ("SCL", "P4-3", "AS5600 SCL"),
        ("SDA", "P4-4", "AS5600 SDA"),
        ("GPIO2", "P3-1", "pot wiper (ADC1)"),
        ("GPIO14", "P3-3", "PLAY button"),
        ("GPIO21", "P3-4", "CUE button")]
y = 160
rows.insert(2, None)
for r in rows:
    if r is None:
        text(TX + 30, y - 8, "both buttons", 12, c="#444"); y += 18; continue
    net, pin, to = r
    el(f'<rect x="{TX}" y="{y - 12}" width="22" height="14" fill="{COL[net]}"/>')
    text(TX + 30, y, f"{pin}", 13, weight="bold")
    text(TX + 72, y, net, 13)
    y += 18
    text(TX + 30, y, to, 12, c="#444")
    y += 26

text(TX, y + 6, "Already on the board", 17, weight="bold")
for s in ["Speaker: 2-pin socket,", "  8 Ω 1.5 W or 4 Ω 2 W",
          "LiPo (optional): battery", "  socket, charges over USB-C",
          "Screen, touch, codec, SD"]:
    y += 19; text(TX, y + 6, s, 12)

y += 36
text(TX, y, "Checks", 17, weight="bold")
for s in ["Jog backwards: DIR to 3V3", "Pitch backwards: swap", "  the pot's ends",
          "CUE/PLAY swapped: swap", "  the GPIO 14 / 21 wires", "Magnet 1-3 mm over the chip",
          "Unwired GPIO2 floats:", "  the tempo wanders", "Power off: hold PLAY 3 s,", "  jog to OK, PLAY"]:
    y += 18; text(TX, y, s, 12)

text(40, H - 36, "Pins: p4/deck/main/board_s3_fnk0104.h. Socket pin orders: Freenove "
     "2.8inch_ESP32-S3_Display_Schematic.pdf (P3 Expanded IO, P4 IIC).", 11, c="#555")
text(40, H - 20, "Build and flash: p4/deck/README.md, \"The Freenove ESP32-S3 Display build\".", 11, c="#555")

svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="11in" height="8.5in" viewBox="0 0 {W} {H}">'
       f'<rect width="{W}" height="{H}" fill="#fff"/>' + "".join(out) + "</svg>")
f = os.path.join(HERE, "s3fnk_wiring.svg")
open(f, "w").write(svg)
print("wrote", f)
if shutil.which("inkscape"):
    pdf = f[:-4] + ".pdf"
    subprocess.run(["inkscape", f, "--export-type=pdf", f"--export-filename={pdf}"], check=True,
                   capture_output=True)
    print("wrote", pdf)
