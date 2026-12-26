# External leads and temperature probe

You buy and wire these yourself. They are not part of the JLCPCB order. **Untested: none have been built.**

## Five fused leads

| Lead | Connects to | Connector |
|---|---|---|
| BAT− | Battery or bus bar − | Insulated alligator clip |
| BAT+ | Battery or bus bar + | Insulated alligator clip |
| CTL− | Controller − | To be decided |
| CTL+ | Controller + | To be decided |
| D | Controller D | To be decided |

**Still to check on the boat:** the type and width of the controller's terminals. Danfoss's sheets do not give them. If they are flat push-on tabs, use insulated push-on connectors instead of clips, because a clip can slip and short + to its neighbour. On + and −, use the piggyback type, rated for the freezer's full current, so its own wires stay connected.

| Qty | Part | Notes |
|---|---|---|
| 1 | Phoenix Contact 1803604, MC 1,5/5-ST-3,81 | 5-way screw plug for J2. Takes 28–16 AWG |
| 5 | Regular blade fuse (ATO/ATC), 1 A | Mini holders are often made for 2 A and up |
| 5 | Covered inline holder for the above | Place each close to the clip end |
| | 18 AWG stranded wire, tinned | Measure the longest run first |
| 2 | Insulated alligator clip | BAT+ and BAT− |
| 3 | Controller connectors | After the terminals are checked |

BAT+ and BAT− should reach the battery, not just the controller. That is how the tester measures voltage lost in the cables.

## Temperature probe

| Qty | Part | Notes |
|---|---|---|
| 1 | 10 kΩ NTC probe, B3950, waterproof stainless steel, 1–3 m cable | Rated to −40 °C. Some stop at −20 or −25 °C |
| 1 | Phoenix Contact 1803578, MC 1,5/2-ST-3,81 | 2-way screw plug for J3 |

- Cut off any plug the probe comes with. The two wires can go either way round.
- **Do not mix it up with the 6.8 kΩ sensor**, which is only for the tester's own battery.
- A thin cable passes through the freezer's door seal best. Tape the tip to the cold plate, or hang it mid-box to read the air temperature.

## Before first use

1. Label both ends of every lead. Match them to the names printed on the sensor board: BAT+, CTL+, D, CTL−, BAT−.
2. With nothing connected to the boat, check each lead with a multimeter, and check that no two are joined.
3. Switch the freezer off at the breaker. Connect BAT− first and remove it last.
4. Never join CTL− to BAT−.
