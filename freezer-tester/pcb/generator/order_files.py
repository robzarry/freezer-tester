"""Turns KiCad's exports into the two CSV files JLCPCB wants. Usage: order_files.py <KiCad position csv> <output folder>"""
import csv, sys, collections
from design import P
ROT = {"U1": 270}    # KiCad and JLCPCB draw this package at different angles
groups = collections.OrderedDict()
for ref, (_, val, fp, lcsc, *_r) in P.items():
    if lcsc: groups.setdefault((val, fp.split(":")[1], lcsc), []).append(ref)
with open(sys.argv[2] + "/bom.csv", "w", newline="") as f:
    w = csv.writer(f); w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #"])
    for (v, fp, c), refs in groups.items(): w.writerow([v, ",".join(refs), fp, c])
with open(sys.argv[2] + "/cpl.csv", "w", newline="") as f:
    w = csv.writer(f); w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
    for r in csv.DictReader(open(sys.argv[1])):
        if r["Ref"] in P and P[r["Ref"]][3]:
            w.writerow([r["Ref"], r["PosX"] + "mm", r["PosY"] + "mm", "Top", (float(r["Rot"]) + ROT.get(r["Ref"], 0)) % 360])
