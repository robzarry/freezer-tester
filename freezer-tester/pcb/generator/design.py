"""The freezer tester sensor board: parts, connections and positions. Used to build both the schematic and the board."""
import uuid
NAME = "freezer-tester"
W, H = 50.0, 86.0                 # same outline and holes as the ESP32-2432S028R display
HOLES = [(4, 4), (46, 4), (4, 82), (46, 82)]
R06, C06 = "Resistor_SMD:R_0603_1608Metric", "Capacitor_SMD:C_0603_1608Metric"
R12 = "Resistor_SMD:R_1206_3216Metric"
MC = "Connector_Phoenix_MC:PhoenixContact_MC_1,5_%d-G-3.81_1x0%d_P3.81mm_Horizontal"
# ref: symbol, value, footprint, LCSC number ("" = you solder it), {pin: net}, board (x, y, angle), sheet (x, y)
P = {
 "J2": ("Connector_Generic:Conn_01x05", "Clip leads", MC % (5, 5), "", {"1": "GND", "2": "CTL_N", "3": "SIG_D", "4": "CTL_P", "5": "BAT_P"}, (25.86, 8.4, 180), (40, 50)),
 "R1": ("Device:R", "100k", R06, "C25803", {"1": "BAT_P", "2": "A0"}, (10.62, 16, 270), (80, 50)),
 "R2": ("Device:R", "10k", R06, "C25804", {"1": "A0", "2": "GND"}, (9, 41.5, 180), (100, 50)),
 "C1": ("Device:C", "100nF", C06, "C14663", {"1": "A0", "2": "GND"}, (9, 43.7, 180), (120, 50)),
 "R3": ("Device:R", "100k", R06, "C25803", {"1": "CTL_P", "2": "A1"}, (14.43, 16, 270), (80, 85)),
 "R4": ("Device:R", "10k", R06, "C25804", {"1": "A1", "2": "GND"}, (9, 48.1, 180), (100, 85)),
 "C2": ("Device:C", "100nF", C06, "C14663", {"1": "A1", "2": "GND"}, (9, 45.9, 180), (120, 85)),
 "R5": ("Device:R", "10k", R06, "C25804", {"1": "CTL_N", "2": "A2"}, (22.05, 16, 270), (80, 120)),
 "C3": ("Device:C", "100nF", C06, "C14663", {"1": "A2", "2": "GND"}, (26, 47.2, 0), (120, 120)),
 "J3": ("Connector_Generic:Conn_01x02", "Probe 10k NTC", MC % (2, 2), "", {"1": "A3", "2": "GND"}, (37.43, 8.4, 180), (40, 155)),
 "R6": ("Device:R", "10k", R06, "C25804", {"1": "+3V3", "2": "A3"}, (26, 51.6, 180), (80, 155)),
 "C4": ("Device:C", "100nF", C06, "C14663", {"1": "A3", "2": "GND"}, (26, 49.4, 0), (120, 155)),
 "R7": ("Device:R", "10k", R12, "C17902", {"1": "CTL_P", "2": "OPTO_A"}, (13, 24, 0), (160, 50)),
 "R8": ("Device:R", "10k", R12, "C17902", {"1": "CTL_P", "2": "OPTO_A"}, (13, 27.5, 0), (180, 50)),
 "D1": ("Device:D", "1N4148W", "Diode_SMD:D_SOD-123", "C81598", {"1": "OPTO_A", "2": "SIG_D"}, (20.5, 28, 270), (205, 50)),
 "U2": ("Isolator:LTV-817S", "LTV-817S-TA1-C", "Package_DIP:SMDIP-4_W9.53mm", "C109227", {"1": "OPTO_A", "2": "SIG_D", "3": "GND", "4": "FLASH"}, (30.5, 28, 0), (240, 50)),
 "R9": ("Device:R", "10k", R06, "C25804", {"1": "+3V3", "2": "FLASH"}, (32, 57, 0), (270, 50)),
 "U1": ("Analog_ADC:ADS1115IDGS", "ADS1115IDGSR", "Package_SO:MSOP-10_3x3mm_P0.5mm", "C37593", {"1": "GND", "3": "GND", "4": "A0", "5": "A1", "6": "A2", "7": "A3", "8": "+3V3", "9": "SDA", "10": "SCL"}, (16, 44, 0), (180, 110)),
 "C5": ("Device:C", "100nF", C06, "C14663", {"1": "+3V3", "2": "GND"}, (26, 44.4, 0), (220, 110)),
 "C6": ("Device:C", "10uF", "Capacitor_SMD:C_0805_2012Metric", "C15850", {"1": "+3V3", "2": "GND"}, (35, 47, 0), (240, 110)),
 "R10": ("Device:R", "4.7k", R06, "C23162", {"1": "+3V3", "2": "SCL"}, (26, 37.8, 180), (260, 110)),
 "R11": ("Device:R", "4.7k", R06, "C23162", {"1": "+3V3", "2": "SDA"}, (26, 40.2, 180), (275, 110)),
 "J1": ("Connector_Generic:Conn_01x05", "To display", "Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical", "", {"1": "+3V3", "2": "GND", "3": "SCL", "4": "SDA", "5": "FLASH"}, (19.92, 66, 90), (230, 155)),
}
def uid(s): return str(uuid.uuid5(uuid.NAMESPACE_URL, NAME + "/" + s))
