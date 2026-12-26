#!/bin/bash
# Rebuilds the schematic and board from design.py. Needs KiCad 10 in /Applications.
set -e; cd "$(dirname "$0")/.."
C=/Applications/KiCad/KiCad.app/Contents
export KICAD10_SYMBOL_DIR=$C/SharedSupport/symbols KICAD10_FOOTPRINT_DIR=$C/SharedSupport/footprints
T=$(mktemp -d)
python3 generator/make_schematic.py freezer-tester.kicad_sch
"$C/MacOS/kicad-cli" sch export netlist -o "$T/n.net" freezer-tester.kicad_sch >/dev/null
"$C/Frameworks/Python.framework/Versions/Current/bin/python3" generator/make_board.py freezer-tester.kicad_pcb "$T/n.net"
"$C/MacOS/kicad-cli" pcb drc --refill-zones --save-board --severity-all --schematic-parity -o "$T/drc.rpt" freezer-tester.kicad_pcb | grep -i found
O=jlcpcb; rm -rf "$O"; mkdir -p "$O" "$T/g"
"$C/MacOS/kicad-cli" pcb export gerbers --no-protel-ext -l F.Cu,B.Cu,F.Paste,F.Mask,B.Mask,F.Silkscreen,B.Silkscreen,Edge.Cuts -o "$T/g/" freezer-tester.kicad_pcb >/dev/null
"$C/MacOS/kicad-cli" pcb export drill --excellon-separate-th -o "$T/g/" freezer-tester.kicad_pcb >/dev/null
"$C/MacOS/kicad-cli" pcb export pos --format csv --units mm --side front -o "$T/pos.csv" freezer-tester.kicad_pcb >/dev/null
rm -f "$T"/g/*.gbrjob; (cd "$T/g" && zip -qX "$T/gerbers.zip" *); cp "$T/gerbers.zip" "$O/"
python3 generator/order_files.py "$T/pos.csv" "$O"
"$C/MacOS/kicad-cli" sch export pdf -o schematic.pdf freezer-tester.kicad_sch >/dev/null
