# JLCPCB quote sheet

**For quoting only. Do not order yet.** The board waits for the terminal D reading. The case waits for real part measurements.

Menu names below are from JLCPCB's website in December 2026. JLCONE may word them differently.

## 1. Sensor board

Upload `pcb/jlcpcb/gerbers.zip`. It should detect 2 layers, 50 × 86 mm.

| Setting | Choose | Can you change it? |
|---|---|---|
| Base material | FR-4 | No |
| Quantity | 5 | Yes |
| Delivery format | Single PCB, 1 design | No |
| Thickness | 1.6 mm | **No, the case is built around it** |
| Colour | Green | Yes; green is usually cheapest |
| Surface finish | LeadFree HASL | ENIG is flatter and costs more. Avoid OSP: you solder the connectors later, and it protects less |
| Copper weight | 1 oz | No need |
| Via covering | Tented | No need |
| Min via hole / diameter | 0.3 mm / (0.4/0.45 mm) | No need; the board uses 0.3 / 0.6 mm |
| Board outline tolerance | ±0.2 mm | No need |
| Gold fingers, castellated holes, edge plating, blind slots | No | No |

## 2. Assembly

Turn on PCB Assembly, then upload `pcb/jlcpcb/bom.csv` and `pcb/jlcpcb/cpl.csv`.

| Setting | Choose | Can you change it? |
|---|---|---|
| Type | Economic | Standard costs more, and is only needed if Economic is refused |
| Side | Top | **No** |
| Quantity | 2 | Yes; 5 adds only a few dollars |
| Confirm parts placement | Yes (about $0.45) | Recommended |

It should match 9 kinds of part, 20 pieces per board:

| Part | Where | JLCPCB number | Price each |
|---|---|---|---|
| ADS1115IDGSR | U1 | C37593 (the only Extended part) | $1.23 |
| LTV-817S-TA1-C | U2 | C109227 | $0.08 |
| 1N4148W | D1 | C81598 | $0.01 |
| 100 kΩ 0603 | R1, R3 | C25803 | under $0.01 |
| 10 kΩ 0603 | R2, R4, R5, R6, R9 | C25804 | $0.01 |
| 10 kΩ 1206 | R7, R8 | C17902 | $0.01 |
| 4.7 kΩ 0603 | R10, R11 | C23162 | under $0.01 |
| 100 nF 0603 | C1–C5 | C14663 | $0.01 |
| 10 µF 0805 | C6 | C15850 | $0.07 |

- **Do not accept substitutes** for U1, U2, D1, R7 or R8 without checking them first.
- A warning that J1, J2 and J3 are missing is expected. You solder those.
- The clip leads and temperature probe are not in this quote. See [LEADS.md](LEADS.md).
- In the placement preview, check U1, U2 and D1 as described in [pcb/README.md](pcb/README.md). Their rotation has not been tried with JLCPCB.

## 3. Case

In 3D printing, upload these three files, quantity 1 each, units mm:

| File | Size it should show | Volume |
|---|---|---|
| `case/base.stl` | 97.7 × 74.0 × 34.5 mm | 48.0 cm³ |
| `case/lid.stl` | 97.7 × 71.2 × 18.4 mm | 12.7 cm³ |
| `case/battery-cover.stl` | 66.0 × 53.8 × 5.8 mm | 7.5 cm³ |

| Setting | Choose | Can you change it? |
|---|---|---|
| Process and material | MJF, PA12 nylon | SLS PA12 should also suit. Avoid PLA (softens in a hot locker) and standard resin (brittle) |
| Flame-retardant nylon | Quote it if offered | Recommended if the price is acceptable |
| Colour | Natural grey or dyed black | Yes |
| Other finishing | None | Paint or coating can make the parts fit too tightly |

A thin-wall warning is expected on the base (0.82 mm) and lid (0.93 mm), between engraved letters. JLCPCB's minimum is 1 mm. This will be corrected before ordering and should hardly change the price.

## 4. Shipping and duty

Set the country to the United States. Compare Global Standard Direct Line (slow, orders under $59 and 1.5 kg) with UPS Express Saver (DDP). Ask whether the boards and case can ship together. Look for duty as its own line at checkout.

## What to expect

Estimates from 26 December 2026, two assembled boards and one case:

| | Estimate | Your quote |
|---|---|---|
| 5 bare boards | $3.20 | |
| Assembly and parts | $16 | |
| Case | $19 | |
| Shipping, slow / express | $3–8 / $26–30 | |
| Duty | $13–35 | |

An assembly price near $50 means Standard was selected.
