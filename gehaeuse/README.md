# Case for the WPS Bridge

**English** · [Deutsch](README.de.md)

3D-printable case for an ESP32 DevKit (38 pins, Micro-USB). The BOOT button can
be pressed from outside, the LED shines through the lid, and “WPS BRIDGE” is
engraved on top. Outer size about 60 × 34 × 21 mm, plus the button.

| File | Content |
|---|---|
| `wps-bridge-plate.stl` | all three parts on one plate, ready to print |
| `wps-bridge-base.stl` | bottom shell (USB cut-out, board supports, room for soldered pin headers) |
| `wps-bridge-lid.stl` | lid with engraving, LED window with light guide, hole for the button |
| `wps-bridge-plunger.stl` | button plunger that presses BOOT |
| `wps-bridge-gehaeuse.scad` | OpenSCAD source, all dimensions are parameters at the top |

## Check your board first

DevKit clones differ by a few millimetres. The positions of the BOOT button and
the LED are assumed for a typical 38-pin board, so measure yours and adjust the
source if needed:

- `btn_x`, `led_x`: distance of button / LED from the board's centre line
- `btn_from_end`, `led_from_end`: distance from the USB edge of the board
- `pcb_l`, `pcb_w`: board length and width
- `btn_h`: height of the button above the board
- `headers = false` if no pin headers are soldered on
- if BOOT is on the other side, make `btn_x` negative

## Printing

- 0.2 mm layers, 2 perimeters, no supports, PLA or PETG.
- All STL files are already oriented for printing. The lid lies with its outside
  face on the bed.
- Tip: a filament change after the first 0.6 mm gives a two-colour engraving.

## Assembly

1. Put the board into the bottom shell, USB socket at the cut-out.
2. Insert the plunger into the lid **from the inside**, the wide flange stays
   inside.
3. Press the lid on until it clicks. The end with the “W” is the antenna end.

## Export after changes

```bash
openscad -D 'part="plate"' -o wps-bridge-plate.stl wps-bridge-gehaeuse.scad
```

`part` can be `base`, `lid`, `plunger`, `plate` or `assembly` (view only). The
comments in the source are in German.
