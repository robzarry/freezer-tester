# Boat freezer tester

Firmware for an ESP32-2432S028R touch display that reads a Danfoss 101N0210 compressor controller. It counts the fault flashes on terminal D, measures supply voltage and cable losses, reads one temperature probe, and suggests what to check. It only listens and never controls the freezer.

It starts and draws correctly on an ESP32-2432S028R (tested 25 December 2026, `cyd` version). It has not been tried with sensors or a freezer yet.

## Parts

- ESP32-2432S028R display, USB cable and USB power bank
- ADS1115 module
- PC817 optocoupler, 1N4148 diode
- Resistors: 1 × 4.7 kΩ ½ W, 2 × 100 kΩ 1%, 2 × 10 kΩ 1% (dividers), 3 × 10 kΩ (optocoupler, probe, A2)
- 4 × 0.1 µF capacitors
- 10 kΩ NTC probe, beta 3950 (change `beta` in `src/logic.h` for another type)
- 5 × 1 A inline fuses (one near the clip in every lead), insulated clips, 1.25 mm 4-pin plug leads. See [LEADS.md](LEADS.md) for exact parts

## Wiring

For circuit diagrams, a test after each stage and a tick-off list, open `wiring.html` in a browser.

Switch the freezer off at the breaker before connecting anything. Go by the pin names printed on your board, since revisions and lead colours differ.

**Fault flashes**

| From | To |
|---|---|
| Controller + | fuse, 4.7 kΩ, PC817 pin 1 |
| Controller D | fuse, PC817 pin 2 |
| 1N4148 | across pins 1 and 2, stripe to pin 1 |
| PC817 pin 3 | ESP32 GND |
| PC817 pin 4 | GPIO 35, and through 10 kΩ to 3.3 V |

Disconnect any fault LED already fitted between + and D while testing.

**ADS1115:** VDD to 3.3 V (never 5 V), GND and ADDR to GND, SDA to GPIO 27, SCL to GPIO 22.

| Input | Connect to |
|---|---|
| A0 | battery +, through a fuse and 100 kΩ; 10 kΩ from A0 to GND |
| A1 | controller +, through the fuse above and 100 kΩ; 10 kΩ from A1 to GND |
| A2 | controller −, through a fuse and 10 kΩ |
| A3 | NTC to GND; 10 kΩ from A3 to 3.3 V |

Put 0.1 µF from each input to GND. Clip the tool's GND to **battery negative**, through its own fuse, and connect that clip first. **All five leads need a 1 A fuse near the clip**, so that a damaged lead cannot draw more than that from the boat's battery. Do not join controller − to the tool's GND.

Run it from a USB power bank. If you connect a laptop, run the laptop on its battery, not a charger. Leave terminals C, P and T alone.

Do not use it where there may be petrol or propane vapour, or beside a battery that is giving off gas. If it gets wet, disconnect it and stop using it.

## Load the firmware

Install PlatformIO:

```bash
python3 -m pip install --user platformio
```

Plug the board into USB, then from this folder:

```bash
python3 -m platformio run -t upload
```

The first run downloads the ESP32 tools and is slow. If a download sits still for several minutes, press Ctrl-C and run it again; finished parts are kept. If the colours are wrong or the picture is garbled, your board probably has the other display chip:

```bash
python3 -m platformio run -e cyd_st7789 -t upload
```

If the board is not found, install the CH340 USB driver. If the upload stalls at "Connecting", hold the BOOT button.

## Bench test before going aboard

1. Power it from USB with nothing attached. The bar should say "No voltage readings", or "D is on constantly" until step 2 is done.
2. Fit the 10 kΩ from GPIO 35 to 3.3 V. **GPIO 35 has no pull-up of its own, so without it you get false flashes.**
3. Touch GPIO 35 to GND. The red LED on the board should light each time. Three touches of about a quarter second each, a two-second pause, then three more should show code 3.
4. Connect the ADS1115. Clip both + leads to the same battery + and the A2 lead to battery −. Measure the battery with a multimeter, open the serial monitor and type that value, for example `cal 12.65`. This is saved.

```bash
python3 -m platformio device monitor
```

Calibrate before relying on the cable-loss figure: with 1% resistors the two readings can differ by a few tenths of a volt on their own.

## Using it

Tap to change screen: live readings, what to do, lows and highs, history. Hold for two seconds on the lows and highs screen to clear them; this does not touch the history.

- A code appears after two matching groups of flashes, so allow about 10 seconds.
- "Lowest controller" and "Most lost" catch the dip as the compressor starts. A very short dip can be missed, because each reading averages about 40 ms.
- Over USB it prints one CSV line a second for logging on a laptop.
- `clear`, `cal reset`, `dump` and `erase history` also work in the serial monitor.

It does not measure current, compressor speed or whether the compressor is running.

## History

Once a minute the tool saves the lowest battery and controller voltage, the most voltage lost, the average temperature and any fault code. It keeps them with the power off. There is room for about 45 days of running, after which the oldest days are dropped a few at a time. Nothing is saved while no lead or probe is connected.

The history screen shows the last 24 hours of running: the lowest controller voltage, with a dashed line at the controller's cut-out, and the temperature. A red tick marks a fault code and a grey line marks the tool being switched on.

To copy everything to a laptop as a CSV file, close the serial monitor and run:

```bash
python3 save_history.py
```

- **The board has no clock.** Records are numbered by session (each switch-on) and seconds since then, so note the date and time you switch it on.
- Connecting a laptop can restart the tool, which starts a new session and loses up to a minute.
- Some USB power banks switch themselves off when little is plugged in. Check yours stays on for an hour before relying on it overnight.
- To start afresh, type `erase history` in the serial monitor. This cannot be undone.

## Test the logic on a computer

```bash
c++ -std=c++17 test_host/test.cpp -o /tmp/freezer-test && /tmp/freezer-test
```

Fault codes and voltage limits come from Danfoss's [101N0210 instruction sheet](https://assets.danfoss.com/documents/30309/AN024186436634es-000501.pdf) and [BD35F data sheet](https://assets.danfoss.com/documents/latest/86554/AI215586436310en-000902.pdf). The sheets do not give the voltage at D or the gap between flashes, so check both on your unit.
