# SPDX-FileCopyrightText: 2026 Dan Newcome
# SPDX-License-Identifier: CERN-OHL-S-2.0
"""encoder_mount.py: holds the AS5600 under the jog shaft, hung from the shell (no-board
deck, FREEDJ_BOARD=none). A plate across the encoder's top, over its header plugs, with a
hole for the shaft tip; four pads down to the PCB's corner holes (M2.5 x 8 thread-forming up
through the PCB); a block at each end under the shell's posts, held by an M3 x 20
countersunk screw from the jog well floor (under the platter).

World frame, as placed in the deck. Print it as it sits (pads and end blocks on the bed):
the plate bridges between them, no supports.
python3 encoder_mount.py -> build/<variant>/encoder_mount.stl
"""
from build123d import *
import machine_params as M

C = (Align.CENTER, Align.CENTER, Align.MIN)
HOLE_R = 7.0                 # shaft tip and e-clip (OD 11.3) pass through
BAR_W = 2 * (abs(M.ENC_HOLES[0][0]) + M.ENC_PAD_D / 2 + 0.6)   # spans the 4 pads

def part():
    jx, jy = M.JOG_C
    z0, t = M.ENC_MOUNT_Z, M.ENC_MOUNT_T
    pcb_top = M.ENC_Z + M.ENC_PCB[2]
    length = 2 * M.ENC_POST_R + M.ENC_POST_D
    p = Pos(jx, jy, z0) * Box(BAR_W, length, t, align=C)
    adds, cuts = [], []
    for x, y in M.ENC_HOLES:
        adds.append(Pos(jx + x, jy + y, pcb_top) * Cylinder(M.ENC_PAD_D / 2, z0 - pcb_top + 0.5, align=C))
        pd, pdepth = M.ENC_PILOT
        cuts.append(Pos(jx + x, jy + y, pcb_top - 0.01) * Cylinder(pd / 2, pdepth, align=C))
    for s in (-1, 1):
        y = jy + s * M.ENC_POST_R
        # down to the pads' level too, so the part stands on pads and blocks to print
        adds.append(Pos(jx, y, pcb_top) * Cylinder(M.ENC_POST_D / 2, M.ENC_POST_BOTTOM - pcb_top, align=C))
        sd, sdepth = M.ENC_MOUNT_SCREW
        cuts.append(Pos(jx, y, M.ENC_POST_BOTTOM - sdepth) * Cylinder(sd / 2, sdepth + 0.01, align=C))
    cuts.append(Pos(jx, jy, z0 - 1) * Cylinder(HOLE_R, t + 2, align=C))
    return p.fuse(*adds).cut(*cuts)

def shell_adds():
    """The two posts, from the top's underside down to the mount."""
    jx, jy = M.JOG_C
    return [Pos(jx, jy + s * M.ENC_POST_R, M.ENC_POST_BOTTOM) *
            Cylinder(M.ENC_POST_D / 2, M.H - M.TOP_T - M.ENC_POST_BOTTOM + 0.5, align=C) for s in (-1, 1)]

def shell_cuts():
    """M3 clearance down each post, countersunk flush in the well floor."""
    jx, jy = M.JOG_C
    floor = M.H - M.WELL_DEPTH
    out = []
    for s in (-1, 1):
        y = jy + s * M.ENC_POST_R
        out.append(Pos(jx, y, M.ENC_POST_BOTTOM - 1) * Cylinder(1.7, floor - M.ENC_POST_BOTTOM + 2, align=C))
        out.append(Pos(jx, y, floor - 1.7) * Cone(1.7, 3.2, 1.71, align=C))   # 90 degree, M3 head 6.0
    return out

if __name__ == "__main__":
    assert M.NOBOARD, "the encoder mount is for the no-board deck (FREEDJ_VARIANT=cyd-flat or cyd-angled)"
    f = M.out("encoder_mount.stl")
    export_stl(part(), f, tolerance=0.05, angular_tolerance=0.1)
    import trimesh; m = trimesh.load(f)
    print(f, (m.bounds[1] - m.bounds[0]).round(1),
          "bodies:", len(m.split(only_watertight=False)), "watertight:", m.is_watertight)
    floor = M.H - M.WELL_DEPTH
    print(f"screw: M3 countersunk, {floor - M.ENC_POST_BOTTOM:.1f} mm through the post + "
          f"{M.ENC_MOUNT_SCREW[1]:.0f} pilot: M3 x 20")
