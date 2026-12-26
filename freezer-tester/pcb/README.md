# Sensor board

50 × 86 mm, two layers, with the same outline and mounting holes as the ESP32-2432S028R display. **Untested: no board has been made yet.**

![Board](board.png)

- `freezer-tester.kicad_pro`: open in KiCad 10. Schematic as a [PDF](schematic.pdf).
- `jlcpcb/`: the three files to upload.
- `generator/build.sh`: rebuilds everything from `generator/design.py`. It overwrites changes made in KiCad.

## Order from JLCPCB

1. Upload `jlcpcb/gerbers.zip`. Keep 2 layers and 1.6 mm; choose lead-free finish.
2. Turn on PCB Assembly, top side.
3. Upload `jlcpcb/bom.csv` and `jlcpcb/cpl.csv`.
4. In the placement preview, check pin 1 on **U1** (dot at top left, next to the R2 side) and **U2** (top left, nearest D1), and that the stripe on **D1** faces the clip connector. Rotate any that are wrong. The preview is the final word: these angles have not been tried with JLCPCB.

J1, J2 and J3 are not in the parts list, so JLCPCB may warn about them. They are the ones you solder.

## Parts you add

| Ref | Part |
|---|---|
| J2 | 5-way 3.81 mm pluggable terminal, right-angle header and screw plug (Phoenix MC 1,5/5-G-3.81 or equivalent) |
| J3 | The same, 2-way |
| J1 | 5-pin 2.54 mm header |
| | 5 × 1 A inline fuses, one near the clip in each lead: BAT+, CTL+, D, CTL−, BAT− |
| | 10 kΩ NTC probe, B3950 |

For exact parts and how to wire them, see [LEADS.md](../LEADS.md).

## Cable to the display

| J1 | Display |
|---|---|
| 3V3 | CN1 3.3V |
| GND | CN1 GND |
| IO27 | CN1 IO27 |
| IO22 | P3 IO22 |
| IO35 | P3 IO35 |

Follow the names printed on the display, not wire colours. CTL− is not BAT−: never join them.
