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

def sd_x():
    """The card's centre across the deck (world x)."""
    hole = M.SCREEN_X + M.LCD_HOLES_DX + M.SD_FROM_HOLE * M.LCD_HOLES[0] / 2
    return hole - M.SD_FROM_HOLE * M.SD_ALONG

def sd_slot():
    """The opening in the back wall for the microSD, in the card's plane (the screen's tilt on
    the angled deck): from the board's rear edge out through the wall, chamfered outside."""
    w, h = M.SD_SLOT_WH
    z = M.GLASS_Z - M.STACK - M.LCD_PCB[2] - M.SD_BELOW            # card centre, face frame
    y0 = M.SCREEN_V + M.LCD_PCB[1] / 2 - 1.0                        # just inside the board's rear edge
    F = M.face_loc() * Pos(sd_x() - M.W / 2, y0, z)
    slot = F * Box(w, 40.0, h, align=(Align.CENTER, Align.MIN, Align.CENTER))
    # fingernail chamfer: the opening grows SD_CHAMFER all round at the wall's outer face
    ch = SD_CHAMFER
    face = Plane(origin=(sd_x(), M.D + 0.01, sd_z_at_wall()), x_dir=(1, 0, 0), z_dir=(0, -1, 0))
    return slot.fuse(extrude(face * Rectangle(w + 2 * ch, h + 2 * ch), ch, taper=45))

SD_CHAMFER = 1.2

def sd_z_at_wall():
    """World z of the card's centre where its plane meets the back wall's outer face."""
    w, h = M.SD_SLOT_WH
    z = M.GLASS_Z - M.STACK - M.LCD_PCB[2] - M.SD_BELOW
    p0 = (M.face_loc() * Pos(0, 0, z)).position
    p1 = (M.face_loc() * Pos(0, 1, z)).position
    t = (M.D - p0.Y) / (p1.Y - p0.Y)
    return p0.Z + t * (p1.Z - p0.Z)
