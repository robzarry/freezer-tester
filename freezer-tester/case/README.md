# Case and battery

**Untested: nothing here has been printed or built.** Have someone who knows lithium batteries check your wiring before the first charge. Charger part heights, the display's USB socket and the slide switch are still estimates, so measure yours before ordering the case.

## Parts

| Part | Notes |
|---|---|
| Charger: Adafruit 4755 (bq24074) | Runs the tester while charging, and pauses charging if the battery is too hot or too cold |
| 5 V booster: Adafruit 4654 (TPS61023) | Feeds the display |
| Battery: Adafruit 328, 3.7 V 2500 mAh, 60 × 50 × 7.3 mm | **Use this exact battery.** Another make's plug can be wired the other way round and still fit |
| Temperature sensor: Vishay NTCLE100E3682JB0 or NTCLE100E3682JB0A | **6.8 kΩ** NTC, B3977. Not the 10 kΩ freezer probe |
| 1N5819 diode | Between the booster and the display |
| Slide switch | Turns the booster off |
| Closed-cell foam, 1 mm | Around the battery |

If the printer offers flame-retardant nylon, choose it. Ordinary PA12 is not normally flame-rated.

## Prepare the charger board

1. **Block the LOAD socket.** Remove it, or fill it with epoxy. The battery plug fits LOAD as well as BATT, and **a battery in LOAD is overcharged with no temperature cut-off.** The booster is soldered to the board's OUT and GND pads instead.
2. **Charge slowly.** Cut the trace on the 1.0A jumper, then bridge the 0.5A jumper. Real charge current: 0.40–0.49 A.
3. **Turn on temperature sensing.** Cut the trace on the THERM jumper. Check with a multimeter that THERM to GND is no longer about 10 kΩ. If the trace is still joined, a broken sensor wire would not stop charging.

## Fit the battery temperature sensor

1. Measure it: about 8.5 kΩ at 20 °C, or 6.8 kΩ at 25 °C.
2. Solder a pair of wires to it, insulate both joints, and connect them to THERM and GND on the charger. It has no polarity.
3. After the tests below, tape the bead flat to the middle of the battery's face. Do not press it in.

| | Typical | Range from part tolerances |
|---|---|---|
| Pauses charging when hot | 37 °C | 33–42 °C |
| Pauses charging when cold | −4 °C | −6 to −1 °C |

These are calculated from the data sheets, not measured. A broken or shorted sensor also pauses charging. The cold limit is slightly below freezing, so do not charge below 5 °C.

## Connect

| From | To |
|---|---|
| Charger OUT / GND pads | booster VIN / GND |
| Booster 5V | 1N5819, stripe towards the display, then display P1 VIN |
| Booster GND | display P1 GND |
| Slide switch | booster EN and GND. Closed is off |
| Battery | charger BATT socket, last of all |

## Before the first charge

Do every step, with the battery outside the case on a surface that will not burn. Stop if any step fails.

1. With the battery unplugged, find + and − on the charger's BATT socket from the board markings. Measure the battery plug with a multimeter. **If + does not meet +, stop. A reversed battery can smoke or catch fire.**
2. Plug in a part-empty battery. Switch the tester off and connect the CHARGE socket through a USB power meter. At room temperature (15–30 °C) it should read about 0.4–0.6 A. More than that means the current jumpers are wrong.
3. Unplug USB and the battery, disconnect one sensor wire and insulate it, then plug both back in. The current must stay close to zero.
4. Unplug both and reconnect the wire. Seal the sensor in a small plastic bag, keeping the battery and boards well away from the water. Plug in and dip only the bag in water measured at 50 °C. The current must fall close to zero, then return as the sensor cools. **Never heat the battery.**
5. Stay with it for the whole of the first charge.

## Charging and use

- **This charger has no time limit.** Unplug it after 8 hours; a plug-in timer on the USB supply will do that for you. If the tester was off and the charge light is still on after 8 hours in a cool room, stop using the battery.
- Charge where you can see it, away from the compressor, between 5 and 30 °C.
- The charge light stays on while charging is paused for temperature.
- **Switch off before plugging in DATA**, or the booster may push power back into the laptop or power bank.
- For long or unattended runs, use DATA with the switch off and nothing in CHARGE. The battery is then neither charged nor used.
- The case is vented and not waterproof. If the tester gets wet, or the battery swells, smells or gets hot, stop using it and do not charge it.
- Do not use it where there may be petrol or propane vapour, or beside a battery that is giving off gas.
