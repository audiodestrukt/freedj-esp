# freedj-esp hardware: a small 3D-printed CDJ

A scaled-down CDJ around the **Hosyond 4" capacitive screen** (LCDwiki MSP4031) the deck already runs on: the CDJ
layout with only a jog wheel, CUE / PLAY and a pitch slider as physical controls,
and the screen at the top. Everything else is touch, on the screen. Designed
2026-10-31; nothing printed yet. (It started around a 3.5" panel, 195 mm deep;
renders 0001–0004 show that version.)

![freedj-esp, 4" screen](cad/renders/freedj_esp/0016-recessed-screen-angled-hero.jpg)

| | |
|---|---|
| Footprint | **160 × 185 mm** (angled; 186 mm flat). Angled: 34 mm tall at the front, 48 mm at the back of the bezel. Flat: 38 mm all over. The top shell fits a 256 mm bed in one piece. The depth is derived from the layout (jog well, an 8 mm gap, the glass with 4 and 5 mm margins), so moving the jog or changing the screen resizes the deck |
| Screen | **Hosyond 4.0" 320×480 capacitive** (ST7796S, FT6336U touch), the panel on the bench. It's the LCDwiki/QDtech **MSP4031** module ([drawing](https://www.lcdwiki.com/res/MSP4030_MSP4031/4.0inch_SPI_Module_MSP4031_Size.pdf)): 108.00 × 60.88 mm board, 60.88 × 94.57 mm glass centred on it, 4.85 mm of glass and tape above the board, 14.8 mm deep with the header. The screen sits **behind the top**: a window shows only the visible area (active area + 0.5 mm, 2.88 mm off-centre away from the header end, as on the panel), straight for 1 mm then chamfered 45° so a finger reaches the edges of the touch area. A 0.5 mm foam gasket sits between the glass and the top. **Four bosses come down from the top to the board** on its four Ø3.2 mounting holes (102.00 × 54.88 mm apart): 6.8 mm OD, with 2.5 mm pilots 6 mm deep for M3 × 5 thread-forming screws (about 3.3 mm of plastic left under the face). The **window is centred on the deck** (and over the jog); the module sits 2.88 mm left of it to make up for its off-centre active area |
| Jog | 100 mm printed platter, knurled rim, with its **shaft printed in one piece** (Ø8.1, a press fit in the 608's 8 mm bore; 7.95 and 8.0 printed loose. `fit_gauge.stl` has 8.05–8.20 pins to tune it). The shaft runs through **two 608 skateboard bearings** pressed into a boss under the top, and the platter's hub sits on the upper inner race. A **DIN 6799 size-6 e-clip** (for 7–9 mm shafts, 11.3 mm OD, so it bears on the inner race only) snaps into a groove just under the lower bearing (z 13.10–13.85) and holds the platter captive between its hub and the clip. The lower bearing sits at z 13.9–20.9 to make room for it (it was at 10–17), so the bearing span is 22.1 mm flat and 18.1 mm angled. Shaft below the platter: **28.0 mm flat, 24.0 mm angled** (the flat shell is 4 mm taller). The hub spacer holds the platter 1.5 mm off the well floor; 0.5 scraped at the rim when pressed. Print the platter upside down, shaft up: only the touch-plate recess needs support. Steel inertia ring (r 38–46 mm, 5 mm) in the platter's underside. Aluminium top plate, which doubles as the capacitive touch electrode. **Optional Pioneer-style platter** (`pioneer_platter.py` → `build/<variant>/platter_pioneer.stl`), modelled on a reference mesh. It has a 2.5 mm base band, then a 45° shoulder with 24 oval finger dimples, then a flat top whose centre seats the same touch plate. Hollow skirt and hub from freedj-3000's jog wheel. The skirt locates the inertia ring, and the same shaft, bearings, cap and encoder are used. 38 cm³ against 61. `FREEDJ_PLATTER=pioneer` puts it in the assembly |
| Jog sensing | Ø4 × 2 mm diametric magnet (the one that came with the breakout) **glued flush into a pocket in the shaft tip** (the pocket centres it on the axis), **1.1 mm over an AS5600** breakout (WWZMDiB): 15/16" (23.8 mm) square, four Ø3.5 corner holes 5/8" (15.9 mm) apart, chip in the middle. The board sits chip up, centred under the shaft, on **four 2.3 mm bosses** (7 mm OD) on the base plate with small M3 heat-set inserts. Its two pin columns sit either side of the chip (VCC/OUT/GND left, DIR/SCL/SDA/GPO right); with right-angle headers the plugs point out to the sides and clear the bearing boss by 0.6 mm. Shallow pockets under both columns take the solder tails; the right one notches the top-right boss, leaving 0.55 mm of wall round its insert. The stack is set by the printed shell: lower bearing at z 10, shaft tip at 9.5 (0.5 mm lead-in), magnet face 9.5, chip top 8.4, board 5.3–6.9. A small Ø4 magnet probably wants a gap under 1.1 mm; the `jog_test_*` prints settle it. The AS5600's working range is 0.5–3 mm |
| CUE / PLAY | Bottom left as on a CDJ. Each button is **a cap and a translucent light ring (amber, green), both put in from below and held by the control board**, with no glue. The ring is a Ø22 tube in the top's Ø22.4 hole, 0.6 mm proud. It has a **Ø23.6 skirt (1 mm wall)** from the top's underside down to the board: the step bears on the underside and the board clamps the skirt. The skirt carries four 0805 LEDs' light up to the ring, with notches in its foot over the LEDs. The Ø19 cap has a **Ø21 flange** under the ring tube, so it can't come out the top, and a **Ø4 nub** onto a **6 × 6 mm SMD tact switch, 7.5 mm tall** (ZX-QC66-7.5TP). It rests on the switch, 0.2 mm under the ring at rest. The flange is chamfered 45° on top, so the cap prints upside down with no supports. Assembly: cap into the ring from the skirt end, ring into the top from below, screw the board on. PLAY and CUE are 24 mm apart, so the skirts are 0.4 mm apart. **Plain version, no rings** (`common/play_cap_plain.stl`, `cue_cap_plain.stl`): a Ø22 cap fills the top's hole itself, and its Ø23.6 flange catches the top's underside. It uses the same shell, board, switch and nub, so the LEDs are optional. A plain cap printed in translucent filament picks up the LEDs' light, since they sit right under its flange. `FREEDJ_BUTTONS=plain` puts plain caps in the assembly and the clash check |
| Pitch | **Bourns PTA6043-2015DPB103**: 60 mm travel, no centre detent (as on the CDJ-3000; zero is a firmware tempo reset, shown by the green tempo-zero LED), 15 mm metal lever, 10 kΩ linear ([datasheet](https://users.ece.utexas.edu/~valvano/mspm0/BournsPTASlidePotentiometer.pdf)). Its 75 × 9 mm frame hangs under the top on **two 3 mm pads**, held by **two M2 × 8 countersunk screws** from above into the frame's tapped holes (71 mm apart). They're flush, because a pan head would catch the knob at the ends of the travel. The slot is travel + lever + 0.6 = **64.6 mm** (was 74), centred on the jog. Each screw hole is 2 mm from the slot end (1.2 mm at the countersink rim). The knob is **CDJ-style**: 14 mm across the slot, tapering from an 11 mm base to a 12 × 5.5 mm flat top, 10 mm tall, with concave finger scoops front and back and a white index line across the top (paint it in). It's a push fit on the lever (1.4 × 4.3 mm socket, 7.2 deep), rides 1 mm above the top, and prints upright, socket down. The pot is **wired to the control board**: three wires soldered to its PC pins, with a JST-XH plug at the board end. Ticks span the 60 mm travel, starting 6 mm right of the slot. The ticks and the LED stay off the 2 mm edge round. In the angled version the frame's back end is 1.5 mm into the dev board's footprint in plan, but 9 mm above its tallest part there |
| Control board | **One PCB under CUE / PLAY**, 42 × 58 mm, designed in [`ctrl-pcb/`](ctrl-pcb/README.md) (tscircuit, routed and DRC-clean, JLCPCB fab files in `ctrl-pcb/fab/`). A **CH32V003** I2C target does the fader ADC, button debouncing and the 8 ring LEDs; the AS5600 shares the I2C bus through the board. **Top side (all SMD, one-side assembly):** the two 6 × 6 × 7.5 mm tact switches, four 0805 LEDs per button on r 11.3 under the ring skirts (notched over them), a resistor per LED inside the skirt, and the MCU with its passives right of the buttons. **Bottom side:** three JST-XH, plugged from below: fader (3) and AS5600 (5: 3V3, GND, DIR, SCL, SDA) on the right edge, the dev board (5: 3V3, GND, SDA, SCL, INT) off the back edge, plus SWIO programming pads. On the P4, use a **separate I2C bus** from the codec/touch one. The board's top face is 6 + 7.5 mm under the top surface (z 20.5 angled, 24.5 flat). **Three bosses come down from the top** (6 mm OD), with 2.2 mm pilots for M2.5 × 6 thread-forming screws from below. The outline, holes, switch centres, LED circle and connector positions come from this CAD (`ctrl-pcb/gen_geom.py`). The board also **holds the buttons in**, so it's needed even before the electronics work |
| Top | USB-A stick slot left of the screen (up the bezel, clear of the screen bosses) with an activity LED; "FREEDJ" engraved below it |
| Dev board | The **Waveshare ESP32-P4-Module-DEV-KIT** (Raspberry Pi B+ footprint: 85 × 56 mm, M2.5 holes 58 × 49 mm apart, 3.5 mm from the edges, per [Waveshare's drawing](https://docs.waveshare.com/ESP32-P4-Module-DEV-KIT)) sits back-right, under the screen, clear of the back-right base boss, on **four 3 mm standoffs printed on the base plate**, 8 mm across, with small M3 heat-set inserts (Ø4.0 bore, 4.5 deep: M3 × 3 or × 4). The board's holes are 2.75 mm (M2.5), so open them to 3.2 mm for M3 screws. Its port end faces the back: **Ethernet and both USB-A pairs come straight out the rear wall**. Its USB-C edge faces right: **power and the USB-to-UART port come out the right side** through openings sized for the plug's overmould (the sockets are about 11 mm in from the outside, so the overmould goes into the wall; very bulky plugs may need a short USB-C extension) |
| Rear | The dev board's Ethernet (Pro DJ Link) and 2 × dual USB-A (DJ2Go etc.); RCA L/R line out (PCM5102A, not placed yet) to their left |
| Assembly | The base plate screws into **four corner bosses** (M3 countersunk into M3 × 5.7 heat-set inserts). Each boss is 9 mm across and 10 mm tall, fused into the two walls, with a 45° cone above it so it prints without supports upside down; being short, they stay clear of the buttons, the USB slot, the screen and the dev board. Rubber feet |

## Variants

Each variant builds into its own folder, `cad/build/<variant>/`, with a `PRINT.md` that lists
exactly what to print for it. Parts that are the same in every variant (button caps, light
rings, knobs, fit gauges) are in `cad/build/common/`. `python3 build_all.py` builds them all
(under a minute); `python3 build_all.py a1s-flat` builds one.

| Variant | Board | Screen | Top | Size (mm) |
|---|---|---|---|---|
| `p4-4in-angled` (default) | P4 dev kit | 4" | 12° bezel | 160 × 184.7 × 34–48 |
| `p4-4in-flat` | P4 dev kit | 4" | flat | 160 × 186 × 38 |
| `p4-2.8in-angled` | P4 dev kit | 2.8" | 12° bezel | 160 × 174.1 × 34 |
| `p4-2.8in-flat` | P4 dev kit | 2.8" | flat | 160 × 175.4 × 38 |
| `a1s-angled` | A1S Audio Kit | 2.8" | 12° bezel | 140 × 154.1 × 32–44.3 |
| `a1s-flat` | A1S Audio Kit | 2.8" | flat | 140 × 155.4 × 32 |
| `cyd-angled` | none (the screen's own ESP32) | 2.8" ESP32-2432S028 | 12° bezel | 140 × 154.1 × 32–43.7 |
| `cyd-flat` | none (the screen's own ESP32) | 2.8" ESP32-2432S028 | flat | 140 × 155.4 × 32 |

**The cyd decks** are the compact deck around the 2.8" "Cheap Yellow Display" (ESP32-2432S028),
whose own ESP32 runs everything: no main board inside. Screen holes 78 × 42 (M2.5 × 5). The
AS5600 (measured: 23 × 23 × 1.65) snaps into a cage under the bearing boss from below, as on
freedj-3000's deck7: four corner posts (an L round each corner, with a stop over it) and two
spring fingers on the front and back edges (6 mm free length, 1.0 thick, 0.5 mm lip with a 45°
lead-in), hung from a rail between the posts. Chip under the shaft at the same 1.1 mm gap; the
header plugs point left and right. The bearings go in from opposite sides, the upper from the
top and the lower from below past the cage (the lips reach in to the 608's own radius), with
the boss's 2.1 mm web between them, open to the outer races only (19.4 mm). Assembly: bearings,
platter, e-clip from below, then snap the encoder in. The screen's microSD comes out through a slot in the back wall
(13 × 2.6, chamfered for a fingernail; 31 mm from the right screen hole, `SD_FROM_HOLE` flips
it); "FREEDJ" is cut 1 mm into the wall below it. Buttons are panel-mount by default here (16 mm hole,
19 mm top; no control board or its bosses; `FREEDJ_BUTTONS=lit` for the caps). The SC6080
fader mounts flush under the top (no pads, M2 × 6 through the top, holes 71 apart per its
drawing): its lever's foot rises into the plate, so the slot is 65.6 long, and the knob
(`slider_knob_sc6080_flush.stl`) is 11.5 tall with a 9.7 mm socket. The USB-C panel-mount extension goes in the right wall near the back, beside the screen
(behind it there's no room: the screen's board runs to 2.7 mm off the rear wall): the socket
sits inside against the plain 2.5 mm wall, held by its own threads with 2 × M3 countersunk from
outside, 16.5 apart; a 9 × 4 opening for the plug, and 27 mm clear inside for its cable housing.
**Measure before printing**: that the plug reaches through the wall, and the glass position on
the screen's board (taken as centred).

Pick one for any script with `FREEDJ_VARIANT=<name>` (the older `FREEDJ_BOARD`,
`FREEDJ_SCREEN` and `FREEDJ_CONFIG` still work). Options on top of a variant change file names
inside its folder, not the folder: `FREEDJ_BUTTONS=panel` → `shell_panel.stl`,
`FREEDJ_PLATTER=pioneer` → `platter_pioneer.stl`, and the assembly is `deck.glb`,
`deck_panel.glb`, `deck_pioneer.glb` and so on. The pot only changes the knob:
`common/slider_knob_pta6043.stl` or `common/slider_knob_sc6080.stl` (the variant's `PRINT.md`
says which).

```
cad/build/
  common/           caps, rings, knobs, gauges, screen adapter, control board outline
  p4-4in-angled/    shell.stl base.stl platter.stl jog_test_*.stl PRINT.md (+ deck.glb, viz/)
  p4-4in-flat/      ...
  a1s-flat/         ...
```

## Angled and flat

| | Angled (the design) | Flat (print this one first) |
|---|---|---|
| Screen | On a 12° bezel, as on a CDJ | Flat in the top |
| Height | 34 mm front, 48 mm back | 38 mm all over: 4 mm more, because the dev board's USB-A stacks (about 23 mm up) sit under the screen, and the flat top has no bezel rise to clear them |
| Printing the shell | Upside down, but the bezel slope then needs supports under the back half | Upside down, flat on the top: no supports. The bearing boss and posts grow straight up from it |
| Build | `build/p4-4in-angled/` | `build/p4-4in-flat/` |

Buttons, slider and connectors are the same parts in both. Three printed parts differ:
the shell, the **base plate** (the flat one is 1.6 mm deeper) and the **platter** (its
printed shaft is 4 mm longer in the flat one), so take all three from the same variant folder.
On the flat print, the engraved "FREEDJ" and the slider ticks are on the bed side, so
they come out as clean as the bed surface allows.

![Flat-top version](cad/renders/freedj_esp/0015-recessed-screen-flat-front.jpg)

![Window and screen bosses, from below](cad/renders/freedj_esp/0017-window-and-bosses-underside.jpg)

![Section through a screen boss](cad/renders/freedj_esp/0018-section-through-screen-boss.jpg)

![Rear: dev board ports and RCA](cad/renders/freedj_esp/0020-devboard-rear-ports.jpg)

![Inside: dev board under the screen](cad/renders/freedj_esp/0021-devboard-inside.jpg)

![Section through the jog: printed shaft, magnet over the AS5600 on its bosses](cad/renders/freedj_esp/0025-encoder-on-bosses-section.jpg)

![AS5600 on its four bosses](cad/renders/freedj_esp/0027-encoder-board-on-bosses.jpg)

![Pitch fader: 60 mm PTA6043, 64.6 mm slot, flush M2 screws](cad/renders/freedj_esp/0031-60mm-pitch-fader.jpg)

![Section through PLAY and CUE: cap flange under the ring, nub on the tact switch, skirts clamped by the board](cad/renders/freedj_esp/0030-button-stack-section.jpg)

![Plain buttons, no light rings: flanges under the top, nubs on the switches](cad/renders/freedj_esp/0032-plain-buttons-section.jpg)

![CDJ-style tempo knob](cad/renders/freedj_esp/0033-cdj-style-knob.jpg)

![The populated control board](cad/renders/freedj_esp/0034-populated-ctrl-board.jpg)

![Populated board in the deck, section through the buttons](cad/renders/freedj_esp/0035-populated-board-in-deck-section.jpg)

## Screen options (for the parametric freedj-1000)

The CAD builds the 4" (default) or the **2.8"** (`FREEDJ_SCREEN=2.8`). The 3.5" is
numbers only. The 2.8" numbers come from LCDwiki's
[MSP2834 drawing](https://www.lcdwiki.com/res/MSP2833_MSP2834/2.8inch_SPI_Module_MSP2834_Size.pdf)
and the 3.5" ones from the [MSP3520 drawing](https://www.lcdwiki.com/res/MSP3520/MSP3520_Size.pdf)
(the red board sold with a stylus); neither is measured yet. All are drawn portrait, with
the 14-pin header at the bottom.

| | 4" MSP4031 (Hosyond, current) | 2.8" MSP2834 (Hosyond IPS) | 3.5" MSP3520 |
|---|---|---|---|
| Controller | ST7796S | **ILI9341V** (IPS: colours inverted) | **ILI9488** |
| Touch | Capacitive, FT6336U on I2C | Capacitive, FT6336G on I2C (same driver) | **Resistive**, XPT2046 on SPI (T_CLK, T_CS, T_DIN, T_DO, T_IRQ) |
| Pins | 14, VCC … SD_CS | the same 14 in the same order: same wiring | |
| Board | 60.88 × 108.00 × 1.6 | 50.00 × 86.00 × 1.6 | 56.34 × 98.00 × 1.6 |
| Holes | 4 × Ø3.2, 54.88 × 102.00, 3.00 in | 4 × Ø3.2 (Ø4.7 pads), **44.00 × 76.08**, 3.00 in | 4 × Ø3.2 (Ø4.7 pads), **49.50 × 92.00**, 3.42 / 3.00 in |
| Glass / panel outline | 60.88 × 94.57, centred | **50.00 × 69.20, as wide as the board**; 6.40 from the top, 10.40 from the bottom | 55.50 × 84.96, centred across, 6.54 from the top / 6.50 from the bottom |
| Active area | 55.68 × 83.52, 2.88 off-centre away from the header | 43.20 × 57.60, centred across, 9.30 from the top: **2.9 off the glass centre** away from the header | **48.96 × 73.44**, centred across, **9.95 from the top, 14.61 from the bottom**: 2.33 off-centre away from the header |
| Stack above the board | 4.85 (CTP 1.35, tape 0.5, TFT 2.5, tape 0.5) | 4.30 (CTP 1.0, tape 0.5, TFT 2.3, tape 0.5) | 4.20 (RTP 1.2, TFT 2.5, tape 0.5) |
| Depth with header | 14.8 | 14.28 | 14.18 |
| Screen bosses | 6.8 OD, M3 × 5 | **5.6 OD, M2.5 × 5** (2.2 pilot, 5 deep): the holes are only 3.4 mm past the glass ends, so the boss is slim; 0.6 mm clear of the glass | |
| Other | | microSD socket on the back | microSD socket on the back; 4-pin SD header at the top edge |

**The 2.8" deck** (`FREEDJ_SCREEN=2.8`, with either `FREEDJ_CONFIG`) is **160 × 174.1 mm
angled, 175.4 flat** (from 184.7 / 186): the bezel is 10.9 mm shorter along the slope. Width
and height don't change: the jog, the buttons and the slider set the width, and the jog
stack and the dev board's USB-A stacks set the height. Variants `p4-2.8in-angled` and
`p4-2.8in-flat`; the platter and the other parts are the same as the 4". The dev board moves 10.6 mm forward with the back wall, further
under the jog, and still clears everything: no clashes with the shell, the pot or the screen
module in either version, and the screen's board is at least 1.6 mm over the USB-A stacks.
A noticeably smaller deck needs a smaller jog: see the A1S compact deck below (80 mm
platter, 140 × 154.1).

The 3.5" window shrinks the deck by about 6 mm in depth (glass 55.5 vs 60.9 mm tall in
landscape). Width doesn't change, because the jog and slider set it.

Two firmware catches with the ILI9488 over SPI:
- **It can't take 16-bit RGB565 over SPI, only 18-bit** (3 bytes per pixel). Every frame
  is 50 % more SPI traffic, so at 40 MHz expect roughly 2/3 of the 4" frame rate (about
  27 fps where the 4" does 41). LVGL needs a convert-to-RGB666 step in the flush.
- **Resistive touch** needs an XPT2046 driver and calibration. It works with the stylus
  or a fingernail, but finger swipes aren't as smooth as on the capacitive 4".

## The A1S compact deck (`FREEDJ_BOARD=a1s`)

A smaller deck for the **AI-Thinker ESP32-A1S Audio Kit** and the **2.8"** screen:
**140 × 154.1 mm angled** (155.4 flat), **32 mm tall** at the front (44.3 at the back of the
bezel). The P4 2.8" deck is 160 × 174.1 × 34. `FREEDJ_BOARD=a1s` implies the 2.8". Variants
`a1s-angled` and `a1s-flat`.

![A1S compact deck](cad/renders/freedj_esp/0036-a1s-compact-hero.jpg)

| | |
|---|---|
| Jog | **80 mm platter** in an 84 mm well (58 knurls, 60 mm touch plate, inertia ring r 28–36 × 5). The same shaft, 608s, e-clip, magnet and AS5600 |
| Layout | Jog at (72, 50); CUE / PLAY and the control board unchanged (CUE 3.7 mm clear of the well); slider 12 mm right of the well (14 on the P4) |
| Height | Set by the jog's bearing stack: 32 mm leaves 2.1 mm between the two 608s (the params assert ≥ 1.5). It can't go lower without moving the encoder stack. The A1S has no tall USB-A stacks, so the flat version is 32 mm too (not 38) |
| Board | Back-right under the screen, on four 3 mm standoffs with small M3 inserts; headphone and line-in jacks out the rear wall, both micro-USBs out the right wall (deep openings for the plug overmould, as on the P4) |
| Dropped | The USB-A stick slot and the RCA jacks: the A1S has no USB host, and its own jacks are the outputs |
| Pitch fader | **SC6080GH B10K 15C** by default here (`FREEDJ_POT=sc6080`; the P4 keeps the PTA6043, and either deck can take either). Same mount as the PTA6043: 75 × 9 frame, M2 × 0.4 tapped holes 71 apart, 60 mm travel, so the same 64.6 mm slot. Its lever's foot is 5 mm wide for 5 mm above the frame, so the pot **hangs 2.2 mm lower, on 5.2 mm pads** (on 3 mm pads the foot rose into the top plate and caught the slot ends; a longer slot would come within 0.8 mm of the countersinks). Use **M2 × 10 countersunk** (0.8 mm into the frame; × 12 if its tapped holes are deeper). The lever is 1.2 thick, so the knob is `common/slider_knob_sc6080.stl` (1.6 mm socket); 4.8 mm of lever goes into the knob (7.0 on the PTA). It's dual gang (6 pins + two Ø2 PCB legs), 7.0 deep; one gang is enough for pitch |
| Panel buttons | Optional, any board: `FREEDJ_BUTTONS=panel` takes bought **16 mm panel-hole pushbuttons** (0.75" across the top) in plain 16.25 mm holes, held by their own nuts under the 4 mm top. Their bodies take the control board's space, so the board and its three bosses go; buttons and fader wire straight to the main board. Both buttons move 1.5 mm right (x 17.5) so PLAY's body clears the front-left corner post (0.6 mm). Only the shell changes: `shell_panel.stl` in the variant folder. The body (16 × 22 mm deep), nut (22 mm, 3 thick) and top height are guesses in `machine_params.py`; the body has to stay above the base plate, 25 mm under the top. If the buttons take a thinner panel than 4 mm, set `PANEL_MAX_T` and the top is thinned round the nut from below |

**The A1S geometry is a placeholder.** Ai-Thinker publishes no dimensioned drawing, so the
outline (90 × 60), holes, jack and USB positions and part heights in `a1s_board.py` are
guesses. Measure the board, edit the one table at the top of `a1s_board.py`, rebuild, and run
`FREEDJ_VARIANT=a1s-flat python3 a1s_board.py` (and `a1s-angled`): it prints the board's placement, its tallest part
against the screen module's lowest point, and any clashes with the shell, the screen, the pot
and the control board (0 with the placeholder, both versions). The SD slot isn't reachable
from outside yet; where it goes depends on which edge it's on.

The A1S firmware drives a 128 × 64 SSD1306 OLED today, not the 2.8" ILI9341V, so the screen
needs a driver on that side before this deck is useful.

## Open questions

- **Screen dimensions are from the MSP4031 drawing**, not measured. The Hosyond
  listing doesn't publish a drawing, and Hosyond usually resells these LCDwiki
  modules, but check with calipers before printing: the hole spacing (102.00 ×
  54.88 mm), the glass outline (94.57 × 60.88) and that the glass is centred on
  the board. They're all in `machine_params.py`. The resistive MSP4021 is slightly
  different (108.04 × 61.74 board, 102.04 × 54.90 holes).
- **The stick slot on top** has nothing behind it yet. Run a short USB-A extension
  (panel-mount female at the slot) from one of the dev board's USB-A ports, or drop the
  slot and use the rear ports.
- **Dev board heights are typical, not measured:** USB-A stacks 15.6 mm, Ethernet
  13.5 mm. In the flat version the USB-A tops are about 1.7 mm below the screen's
  board components; check yours before printing.
- **Jog top touch:** capacitive through the aluminium plate (first choice), or a
  floating platter on a microswitch. Capacitive needs a P4 touch-capable pin free.
  This is what lets the deck scratch while playing, not only when paused.
- **AS5600 board:** size and hole spacing measured with a ruler, pin columns placed
  from the listing photo (±0.5 mm). Check that the tails land in the pockets.
- **Magnet:** Ø4 × 2 mm, measured 2026-11-02 (`MAGNET`). The pocket is Ø4.15 × 2.1 deep (0.1 for glue, `MAGNET_GLUE`), so it
  sits flush and centred. `magnet_gauge.stl` has holes from 4.1 to 4.4
  for tuning `MAGNET_FIT`. The earlier guess (Ø6 × 1.6) left the real magnet 0.6 mm down in
  the pocket and up to 1.5 mm off the axis. Stacking magnets to close that gap made it
  worse: stacked diametric magnets snap together with opposite poles, and the angle at
  rest wandered over ±330 counts.
- **Gap test prints:** `jog_test_1_1.stl`, `jog_test_0_8.stl`, `jog_test_0_5.stl` in each
  variant folder (from `jog.py`; the shaft length differs per variant). Each is a 1" disc on the real 8 mm shaft with its tip lengthened so the
  magnet sits 1.1, 0.8 or 0.5 mm from the chip, if the board sits where the CAD puts it.
  The gap is engraved on top. Fit each one and run serial `R` and `E`. Choose the one with
  the lowest AGC and a ±1–2 count spread at rest, then set `AIR_GAP` to it.
- **Platter retention:** e-clip (DIN 6799 size 6) in a groove under the lower bearing
  (`ECLIP`, `CLIP_CAP` in machine_params.py). The tip, magnet and encoder didn't move: the
  lower bearing moved up 3.9 mm instead. Below the groove there's 1.5 mm of solid shaft over
  the magnet pocket. Fit the clip from below with the base off. Pull it to lift the platter out.
- **AS5600 output:** read over **I2C** (0x36, on the codec/touch bus for now: SDA pin 3,
  SCL pin 5, doubled up on the touch wires), polled at 500 Hz from core 0. Firmware
  `main/as5600.cpp`; analog OUT on pin 7 is the fallback when nothing answers at boot.
  I2C won on the bench: ±1 count at rest against the ADC's ±40, and it reports when it
  loses the magnet. **Air gap:** the chip said "too weak" (AGC 128, magnitude ~148) with
  the magnet on the printed shaft and was solid at ~1 mm (AGC 0, magnitude ~2,080), so
  measure the real magnet and gap before trusting `AIR_GAP`.
- **Firmware:** a native input driver (pulse counter, ADC, GPIO, touch) that feeds
  the same `DeckEvent`s the DJ2Go does today.

## Suggested build order

1. The jog module alone, wired to the dev board. Feel is the product and the riskiest part.
2. Slider and buttons on a test plate.
3. The shell and base, once the board fit is measured.

## CAD

build123d, parametric. Every shared dimension is in `cad/machine_params.py`, and
parts are placed by named mate points, so changing a number moves everything
that depends on it.

| File | What |
|---|---|
| `machine_params.py` | All shared dimensions, the variant table, output paths, and `place()` |
| `build_all.py` | Builds every variant's printable parts into `build/<variant>/` and `build/common/`, with a `PRINT.md` per variant |
| `shell.py` | Top shell: jog bearing boss, button holes, control board bosses, pitch slot with the pot's pads and countersunk M2 holes, screen opening and its 4 screw bosses, rear cutouts |
| `base.py` | Base plate and feet |
| `jog.py` | Platter with its printed shaft, shaft fit gauge, touch plate, centre cap, inertia ring, bearings, magnet, AS5600 board and header |
| `controls.py` | Button caps and light rings (printable), slider knob, PTA6043 pot stand-in, LEDs |
| `ctrlboard.py` | Control board: outline (DXF), holes, switch/LED/connector positions, stand-ins |
| `ctrl_fit.py` | The **populated** control board (tscircuit GLB, real part models) placed in the deck: test-fit STLs (`build/<variant>/ctrl_board_pop.stl` in the deck frame, `build/common/ctrl_board_pop_local.stl` alone; `build/common/ctrl_board_print.stl` is a printable stand-in, one solid without the connectors, printed flat), a clash check against the shell, rings, caps and base, and render scenes |
| `stock.py` | Bought parts as stand-ins: LCD (touch glass, TFT, board, header), screws, connectors |
| `devboard.py` | The Waveshare dev board stand-in (board, ports, header, module), its placement in the deck and its wall openings |
| `a1s_board.py` | The ESP32-A1S Audio Kit stand-in for `FREEDJ_BOARD=a1s` (same interface as `devboard.py`; placeholder dimensions), plus its clash check |
| `screen_adapter_32.py` | Adapter that holds a 3.2" MSP3223 in the 4" shell's window, for trying screen sizes |
| `machine.py` | The assembly, exported as GLB (plus a cutaway through the jog) |
| `machine_flat.py` | The same assembly in the flat-top configuration |
| `screen_mock.py` | A picture of the play screen for the render, laid out from `main/ui.cpp`. The waveform is synthetic |
| `deck_render.py` | Headless Blender render (Cycles, GPU) |

```bash
cd p4/deck/hardware/cad
python3 build_all.py                     # every variant: build/<variant>/*.stl + PRINT.md, build/common/*.stl
python3 build_all.py a1s-flat --panel    # one variant, plus its panel-button shell
FREEDJ_VARIANT=a1s-flat python3 shell.py # one part of one variant (each STL is checked watertight)
python3 screen_mock.py && FREEDJ_VARIANT=p4-4in-angled python3 machine.py   # build/p4-4in-angled/deck.glb, deck_cut.glb
LC_ALL=C LANG=C blender -b -P deck_render.py -- build/p4-4in-angled/deck.glb build/hero.png --dist 3.4
LC_ALL=C LANG=C blender -b -P deck_render.py -- build/p4-4in-angled/deck_cut.glb build/cut.png \
    --az 90 --el 14 --dist 2.0 --target 0.08,0.07,0.022 --exposure -0.3
```

Renders worth keeping go in `cad/renders/freedj_esp/` with a line in its `INDEX.md` that names the variant.

## License

Copyright (c) 2026 Dan Newcome. The hardware in this directory (CAD sources,
the STL/DXF/GLB files they generate, renders and these docs) is licensed under
the [CERN-OHL-S-2.0](LICENSE). If you make and ship a deck from it, publish
your changed design under the same licence, and show the source location
(<https://github.com/audiodestrukt/freedj-esp>) on the case or in its docs.
The firmware is GPL-3.0-or-later; see [COPYRIGHT.md](../../../COPYRIGHT.md).
