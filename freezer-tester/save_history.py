#!/usr/bin/env python3
"""Copies the freezer tester's stored history to a CSV file. The history stays on the board."""
import csv, glob, sys, time
from datetime import datetime
import serial  # comes with PlatformIO

ports = sys.argv[1:] or glob.glob("/dev/cu.usbserial*") + glob.glob("/dev/cu.wchusbserial*") + glob.glob("/dev/ttyUSB*")
if not ports:
    sys.exit("Board not found. Plug it in, or give its port: python3 save_history.py COM3")
s = serial.Serial()
s.port, s.baudrate, s.timeout, s.dtr, s.rts = ports[0], 115200, 1, False, False
s.open()
time.sleep(3)  # opening the port can restart the board
s.reset_input_buffer()
s.write(b"\ndump\n")
rows, inside, heard = [], False, time.time()
while time.time() - heard < 15:
    line = s.readline().decode("utf8", "replace").strip()
    if not line:
        continue
    if line == "# history begin":
        inside = True
    elif line.startswith("# history end"):
        want = int(line.split()[-1])
        break
    elif inside and not line.startswith(("#", "[")):
        rows.append(line.split(","))
    if inside:
        heard = time.time()
else:
    sys.exit("The board stopped answering, so nothing was saved. Close any serial monitor and try again.")
if len(rows) - 1 != want or any(len(r) != 7 for r in rows):
    sys.exit(f"The copy was incomplete ({len(rows) - 1} of {want} records), so nothing was saved. Try again.")
name = datetime.now().strftime("freezer-history-%Y%m%d-%H%M%S.csv")
with open(name, "w", newline="") as f:
    csv.writer(f).writerows(rows)
print(f"Saved {want} records to {name}")
