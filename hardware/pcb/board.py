"""Vehicle health reader board. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("vehicle_health", "Vehicle health board", outline=[(-19.5, -4.5), (19.5, -4.5), (19.5, 41.0), (-19.5, 41.0)], radius=1.5, date="2026-12-26",
          holes=[(-16.8, -1.8, 2.2), (16.8, -1.8, 2.2)],
          notes=["Pins as in vehicle_health.ino: D0 button to GND, held for 3 seconds to forget the adapter. D6 and D7 are free.",
                 "5 V comes from a USB charger in the car's socket, into the XIAO's own USB socket.",
                 "C3 lies on the XIAO's battery pads: its charger fills it to 4.2 V. Never connect a lithium cell here, a parked car gets too hot for one."])
b.core(xiao=(-9.3, 30.0), wio=(9.3, 30.0), rot=0, d0="FORGET", d6=None, d7=None)
b.radio_caps(c10u=(5.8, 33.4), c100n=(10.6, 33.4))
B = "Power for the last report"
b.add("C3", "Device:C_Polarized", "boodskap:Supercap_5.4V_Lying", "1.5F 5.4V", {1: "BAT+", 2: "GND"}, (-16.9, 9.4), 0, "Eaton PHV-5R4V155-R",
      "Supercapacitor 1.5 F 5.4 V, two cells in one, 16.8 x 8.5 x 21.5 mm, lying flat", B)
b.add("SW1", "Switch:SW_Push", "Button_Switch_THT:SW_PUSH_6mm", "FORGET", {1: "FORGET", 2: "GND"}, (10.4, 9.0), 0, "Push button 6 x 6 x 5 mm", "Push button 6 x 6 mm, 5 mm high", "Button")
run(b)
