# SPDX-FileCopyrightText: 2026 Dan Newcome
# SPDX-License-Identifier: CERN-OHL-S-2.0
"""noboard.py: the deck with no main board (FREEDJ_BOARD=none). The screen (ESP32-2432S028)
has its own ESP32, so nothing sits on the base plate. Same interface as devboard.py and
a1s_board.py; the only wall opening is the USB-C panel-mount socket in the right wall.
"""
from build123d import *
import machine_params as M

HOLES, VENTS, STANDOFF = [], [], 0.0
LOC = Pos(0, 0, 0)
# The USB-C socket: in the right wall, near the back, beside the screen. The screen's board
# runs to 2.7 mm off the rear wall and down to 13 mm off the floor, so there's no room behind
# it, and right of it the rear wall has only 27 mm clear of the corner post.
# Here it sits between the fader's far end and the back-right corner post, its plug pointing
# in past the screen board's end.
_POT_END = M.SLIDER_C + M.POT_FRAME[1] / 2
_POST_Y = M.D - 7.5 - 4.5                    # back-right corner post's front edge (shell.POST_INSET, CORNER_POST_D / 2)
USBC_Y = (_POT_END + _POST_Y) / 2
assert USBC_Y - (M.USBC_HOLES + 6) / 2 > _POT_END + 1 and USBC_Y + (M.USBC_HOLES + 6) / 2 < _POST_Y - 1, "USB-C flange doesn't fit"

def deck_xy(u, v):
    return (u, v)

def board():
    return None

def ports():
    return []

def parts():
    return []

def shell_cuts():
    """The plug opening and two M2.5 clearance holes, countersunk on the outside, in the right wall."""
    w, h = M.USBC_PANEL
    d, csk = M.USBC_SCREW
    cuts = [Pos(M.W, USBC_Y, M.USBC_Z) * Box(4 * M.WALL, w, h)]
    for s in (-1, 1):
        at = Pos(M.W + 0.01, USBC_Y + s * M.USBC_HOLES / 2, M.USBC_Z) * Rot(0, -90, 0)   # local +z: into the deck
        cuts.append(at * Pos(0, 0, -1) * Cylinder(d / 2, 2 * M.WALL + 2, align=(Align.CENTER, Align.CENTER, Align.MIN)))
        cuts.append(at * Cone(csk / 2, d / 2 - 0.01, (csk - d) / 2, align=(Align.CENTER, Align.CENTER, Align.MIN)))
    return cuts

def shell_adds():
    return []

def socket():
    """The extension's socket, for the assembly: flange outside, body through the wall."""
    w, h = M.USBC_PANEL
    inner = M.W - M.WALL
    flange = Pos(inner - 1.0, USBC_Y, M.USBC_Z) * Box(2.0, M.USBC_HOLES + 6, 8.0)   # against the wall's inside
    hl, hw, hh = M.USBC_HOUSING   # the extension's moulded cable housing behind it (a clearance envelope)
    body = Pos(inner - 2.0 - hl / 2, USBC_Y, M.USBC_Z) * Box(hl, hw, hh)
    return flange.fuse(body)

def free_inward():
    """Clear run from the wall's inside, along the socket's axis, to the screen board's end."""
    return (M.W - M.WALL) - (M.SCREEN_X + M.LCD_PCB_DX + M.LCD_PCB[0] / 2)
