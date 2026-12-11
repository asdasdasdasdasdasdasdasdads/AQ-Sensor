# Enclosure

Five printed parts: **front shell**, **back cover**, **stand bracket**, **leg** and **brace**.
The sensor sits in its own compartment under the display, behind a partition, so
the display's heat doesn't skew the temperature and humidity readings.

## Files to print

`print/` has the five finished parts as 3MF and binary STL (millimetres):
`front-shell`, `back-cover`, `stand-bracket`, `leg`, `brace`.

## Source

`AirMonitorEnclosure_Fusion/` is the Autodesk Fusion script that generates the
parts (Utilities › Scripts and Add-Ins › add the folder). Put
`SEN6x_Example_Retainer.STEP` beside it first (see [../docs/CAD-SOURCES.md](../docs/CAD-SOURCES.md)).

> The final printed design was refined by hand in Fusion after running the
> script: chamfers and fillets, breakout and Grove post positions, back cover
> support posts and extra display vents. The script reproduces the base design,
> not every hand edit.

## Material and printer

ABS works (an enclosed printer such as the Flashforge Dreamer); ASA is better
if you have it (more UV-stable, warps less).

## Print orientation (no supports needed)

| Part | Orientation |
|---|---|
| Front shell | Screen face down |
| Back cover | Outer face down |
| Stand bracket | Flat |
| Leg | On its side |
| Brace | Flat |

## Fasteners

All self-tapping pan heads, screwed into printed pilot holes:

| Where | Screw |
|---|---|
| Grove terminal → its posts | M2 × 5 |
| SEN6x breakout → its posts | M2.3 × 5 |
| Stand bracket → back cover (from inside the cover) | M3 × 6 |

The display board is held by snap hooks in the front shell; the back cover's
support posts sit just behind the board's standoffs so the screen doesn't flex
when touched. The back cover clips into the shell.

## Stand

The leg has four notches (about 20°, 25°, 30° and 34° back from vertical). The
bottom notch (most upright) is close to tipping forward on a smooth surface:
use the second notch, or add small rubber feet.
