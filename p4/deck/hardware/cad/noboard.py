# SPDX-FileCopyrightText: 2026 Dan Newcome
# SPDX-License-Identifier: CERN-OHL-S-2.0
"""noboard.py: the deck with no main board (FREEDJ_BOARD=none). The screen (ESP32-2432S028)
has its own ESP32, so nothing sits on the base plate. Same interface as devboard.py and
a1s_board.py; the only wall opening is the USB-C panel-mount socket in the rear wall.
"""
from build123d import *
import machine_params as M

HOLES, VENTS, STANDOFF = [], [], 0.0
LOC = Pos(0, 0, 0)
USBC_X = M.W / 2             # rear wall, on the deck's centre line (behind the screen)

def deck_xy(u, v):
    return (u, v)

def board():
    return None

def ports():
    return []

def parts():
    return []

def shell_cuts():
    """The socket's opening and its two M3 pilots, through the rear wall and its pad."""
    w, h = M.USBC_PANEL
    deep = 2 * (M.WALL + M.USBC_PAD[2]) + 2
    at = Pos(USBC_X, M.D, M.USBC_Z)
    cuts = [at * Box(w, deep, h)]
    for s in (-1, 1):
        cuts.append(Pos(USBC_X + s * M.USBC_HOLES / 2, M.D + 1, M.USBC_Z) * Rot(90, 0, 0)
                    * Cylinder(1.25, 1 + M.WALL + M.USBC_PAD[2] - 0.8, align=(Align.CENTER, Align.CENTER, Align.MIN)))
    return cuts

def shell_adds():
    """A pad thickening the rear wall inside, so the M3 pilots have something to bite."""
    pw, ph, pt = M.USBC_PAD
    return [Pos(USBC_X, M.D - M.WALL - pt / 2 + 0.5, M.USBC_Z) * Box(pw, pt + 1, ph)]

def socket():
    """The extension's socket, for the assembly: flange outside, body through the wall."""
    w, h = M.USBC_PANEL
    flange = Pos(USBC_X, M.D + 1.0, M.USBC_Z) * Box(M.USBC_HOLES + 8, 2.0, h + 4)
    body = Pos(USBC_X, M.D - 10, M.USBC_Z) * Box(w - 0.5, 20, h - 0.5)
    return flange.fuse(body)
