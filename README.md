# Freezer tester

A portable tester for boat freezers with a Danfoss 101N0210 compressor controller, built on an ESP32-2432S028R display.

- `freezer-tester/`: [firmware and build notes](freezer-tester/README.md), and the [wiring guide](freezer-tester/wiring.html) for a hand-wired version
- `freezer-tester/pcb/`: [sensor board](freezer-tester/pcb/README.md) with JLCPCB order files
- `freezer-tester/case/`: [case and battery](freezer-tester/case/README.md) build notes, with files for 3D printing
- `freezer-tester/LEADS.md`: [clip leads and temperature probe](freezer-tester/LEADS.md) to buy and wire
- `freezer-troubleshooter.html`: step-by-step fault finder that works offline
- `freezer-test-sheet.pdf`: printable multimeter and oscilloscope checks

**Status:** the firmware runs on the display. The sensors, the board, the case, the battery and the connection to a real controller are untested. Read the case notes in full before building the battery version.

Related projects: [ieb/fridgeController](https://github.com/ieb/fridgeController) and [ESP32-Cheap-Yellow-Display](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display).
