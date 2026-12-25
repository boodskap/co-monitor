"""Carbon monoxide monitor board for its own case. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("co_monitor", "Carbon monoxide monitor board",
          outline=[(-32.4, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (0.0, 41.7), (0.0, 50.9), (12.0, 50.9), (12.0, 41.7), (32.4, 41.7), (32.4, 48.3),
                   (38.9, 48.3), (38.9, 90.2), (32.4, 90.2), (32.4, 96.6), (0.0, 96.6), (0.0, 56.5), (-9.6, 56.5), (-9.6, 59.6), (-32.4, 59.6)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (36.0, 86.0, 2.2), (3.2, 94.0, 2.2)],
          notes=["Uncertified. It must not replace a certified carbon monoxide alarm.",
                 "Pins as in co_monitor.ino: D0 amplifier, D6 buzzer (LOW = on), D7 button and test pulse for the cell (never HIGH).",
                 "D0 must not reach the radio board: its 10 k to 3V3 would spoil the reading. U2 pin 1 stays open.",
                 "The amplifier is the one of the wiring diagram, with two single MCP6041 in place of one double MCP6042."])
b.core(xiao=(11.1, 61.8), wio=(29.7, 61.8), rot=0, d0="CO_OUT", d6="BUZZER", d7="TEST")
b.battery(plug=(-29.2, 48.0), fet=(26.4, 69.0), res=(31.2, 69.0))
b.radio_caps(c10u=(26.4, 65.2), c100n=(31.2, 65.2))
B = "Buzzer"
b.pnp_switch(2, "BUZZER", "BUZZ+", q=(-4.2, 53.6), rb=(9.0, 55.8), rp=(13.6, 55.8), block=B)
b.add("BZ1", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", "3V active", {1: "BUZZ+", 2: "GND"}, (-18.3, 52.0), 0, "Active 3 V, 12 x 9.5 mm, pins 7.6 mm", "Active buzzer 3 V, 12 mm, at most 30 mA", B, {1: "+"})
b.add("D1", "Diode:1N4148W", "Diode_SMD:D_SOD-123", "1N4148W", {1: "BUZZ+", 2: "GND"}, (-14.0, 44.2), 0, "1N4148W", "Diode, SOD-123, takes the buzzer coil's kick", B)
B = "Test button"
b.jst("J2", "XH", 2, "BUTTON", {1: "TEST", 2: "GND"}, (-29.0, 55.6), 0, None, B)
B = "Steady side of the cell: 0.3 V"
b.res("R6", "1M", {1: "+3V3", 2: "VREF"}, (22.4, 93.6), 0, block=B)
b.res("R7", "100k", {1: "VREF", 2: "GND"}, (22.4, 90.4), 0, block=B)
b.cap("C3", "100nF", {1: "VREF", 2: "GND"}, (22.4, 87.2), 0, block=B)
b.add("U3", "Amplifier_Operational:MCP6001-OT", "Package_TO_SOT_SMD:SOT-23-5", "MCP6041", {1: "CELL_DRIVE", 2: "GND", 3: "VREF", 4: "CELL_DRIVE", 5: "+3V3"}, (14.8, 91.0), 0, "MCP6041T-I/OT", "Nanopower operational amplifier, SOT-23-5", B)
b.cap("C6", "100nF", {1: "+3V3", 2: "GND"}, (14.8, 94.6), 180, block=B)
b.res("R8", "220", {1: "CELL_DRIVE", 2: "CELL_C"}, (8.6, 90.6), 90, block=B)
B = "Cell current to voltage"
b.jst("J3", "XH", 3, "CO CELL", {1: "CELL_W", 2: "GND", 3: "CELL_C"}, (29.6, 77.6), 0, {1: "W", 3: "C"}, B)
b.res("R9", "10k", {1: "VREF", 2: "AMP_P"}, (22.4, 83.6), 0, block=B)
b.res("R10", "10M", {1: "AMP_P", 2: "TEST"}, (28.4, 83.6), 0, block=B)
b.add("U4", "Amplifier_Operational:MCP6001-OT", "Package_TO_SOT_SMD:SOT-23-5", "MCP6041", {1: "AMP_OUT", 2: "GND", 3: "AMP_P", 4: "CELL_W", 5: "+3V3"}, (14.8, 82.0), 0, "MCP6041T-I/OT", "Nanopower operational amplifier, SOT-23-5", B)
b.cap("C7", "100nF", {1: "+3V3", 2: "GND"}, (14.8, 85.6), 180, block=B)
b.res("R11", "100k", {1: "CELL_W", 2: "AMP_OUT"}, (14.8, 78.2), 0, block=B)
b.cap("C4", "100nF", {1: "CELL_W", 2: "AMP_OUT"}, (14.8, 75.2), 0, block=B)
B = "To pin D0"
b.res("R12", "10k", {1: "AMP_OUT", 2: "CO_OUT"}, (22.4, 79.0), 0, block=B)
b.cap("C5", "100nF", {1: "CO_OUT", 2: "GND"}, (22.4, 75.8), 0, block=B)
run(b)
