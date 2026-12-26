# Vehicle Health Reader

A small box for a car or light van. It asks a bought Bluetooth adapter in the car's diagnostic port for the fuel level, engine temperature, battery voltage and number of fault codes, and reports them with the trip's distance by LoRa radio. You can print and build it yourself. It only reads: its program holds a fixed list of questions, and none of them clears a code or changes the car.

![The closed reader, with its name, the slot for the lights and a groove for a cable tie](docs/images/closed.png)

The case is 64 × 51 × 30 mm.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.

> [!CAUTION]
> - **Never near the pedals.** Nothing may hang, slide or fall into the driver's foot space. That goes for the adapter too: if it sticks out where a foot or knee can touch it, do not use it in this car.
> - **Away from airbags.** Not on or beside an airbag cover, and not where it can fly at somebody in a crash.
> - **Never connect a lithium cell.** A parked car gets too hot for one. This design uses a capacitor instead.
> - **An adapter that never sleeps can empty the car's battery** in days or weeks. Choose one that sleeps, or unplug it when you park.
> - **Do not read the web page or set anything up while driving.**
> - **Only 12 V cars and light vans.** Not for 24 V trucks and buses, and not for motorcycles.

## Who it is for

Delivery and service fleets, taxi and rental companies, schools and hospitals with their own cars, farms, building sites and families: anybody who wants to see at the yard which car needs fuel, a new battery or a workshop.

**It must not be used for** safety decisions while driving, speed or toll records, or in place of a workshop's check. Reports are minutes apart and can get lost.

**Ask first, and tell the drivers.** Use it only with the owner's permission. It reports when a trip ended and how long it was, so everyone who drives the car must know about it. It does not know where the car is. Do not hide it in anybody's car.

**No explosive areas.** Do not power it at a fuel pump, in a fuel store, or where gas or vapor can gather.

## What it does

- **Reports every 5 minutes on the road,** or at the time you set, and once more when a trip is over.
- **Warns** when the car's battery is low or the coolant is too hot, by the limits you set. The car's own dashboard warnings always come first.
- **Counts the fault codes** that the car has stored, and tells whether the engine light is on. It does not read which codes they are.
- **Leaves out what the car does not tell.** Many cars do not give a fuel level. Then there is no `fuel` in the report, and no guess.
- **Lets the adapter sleep** after the engine stops.
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform. It can also report to a LoRaWAN gateway.

**It is heard only within radio range** of your receiver or a gateway, so reports from the road are often lost. The last report of a trip, back at the yard, is the one to count on.

```mermaid
flowchart LR
  C[Car's diagnostic port] --- A[Bought Bluetooth adapter]
  A <-- Bluetooth, read only --> R[Vehicle health reader]
  P[USB charger in the 12 V socket] --> R
  R -- LoRa --> H[Home receiver]
  R -- LoRaWAN --> G[Gateway and network server]
  H -- Wi-Fi --> B[Boodskap]
  G --> B
```

## How it fits together

![Cutaway of the reader on a shelf in the car](docs/images/cutaway.png)

![Exploded view of the reader with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model and show the hand-wired boards. Small details on the bought boards are simplified. The antenna, screws and wires are not drawn.

## Parts and cost

About **₹2,900** for one reader, before delivery, tax and the adapter. Prices were found in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| Supercapacitor 1.5 F, 5.4 V, Eaton PHV-5R4V155-R ([DigiKey India](https://www.digikey.in/en/products/detail/eaton-electronics-division/PHV-5R4V155-R/3878057)) | 747 |
| USB charger for the car's 12 V socket, from a known maker | 300 (est.) |
| USB-C cable, just long enough for its place | 100 (est.) |
| Push button 6 × 6 mm, 5 mm high, and two small capacitors. Only for the circuit board | 15 (est.) |
| Screws: 4 countersunk M2.5 × 12. For the circuit board also 2 pan head M2 × 5 | 25 (est.) |
| About 62 g of ASA filament | 95 (est.) |
| Strong hook-and-loop tape made for cars, 2 cable ties up to 4.8 mm wide, wire | 100 (est.) |

### Choosing the adapter

It has to be a **Bluetooth Low Energy** (BLE, "4.0" or "for iPhone") OBD-II adapter that understands ELM327 commands **and sleeps by itself.** Bluetooth "2.0" or "Classic", and Wi-Fi ones, do not work. None has been tried with this reader.

| Adapter | What we found |
|---|---|
| OBDLink CX | About ₹12,300 to 12,800 from importers. Its maker states under 2 mA asleep. It encrypts, and pairs only in the first minutes after you plug it in |
| Vgate vLinker MC+ or iCar Pro BLE | US$24 to 62 abroad. No Indian price found. Sellers state about 3 mA asleep. Some say it must be plugged in again to wake up |
| Cheap "ELM327" copies | Many never sleep, take tens of milliamperes all the time, and answer to anybody nearby. **Unplug them when you park** |

An adapter that is always plugged in is open to anybody in Bluetooth range if it does not ask for pairing. That person could send it more than this reader ever does.

## Printing

> [!TIP]
> Measure the plug of your USB cable first. Its opening is 13.5 × 8 mm. If yours is thicker, change `plug_plan` in [`case.part.txt`](hardware/source/case.part.txt).

**Use ASA only.** PLA and PETG go soft in a parked car. Print with 0.2 mm layers and a closed printer or a draft shield, in a room with fresh air, because ASA smells and gives off fumes. The files in [`hardware/stl`](hardware/stl) have the parts as they sit in the reader: turn the lid upside down. In the plate file both already lie the right way. Nothing needs supports.

| File | Copies | Walls | Infill |
|---|---|---|---|
| `case.stl`, for the circuit board | 1 | **6** | **100%** |
| `case_hand_wired.stl`, **instead of** `case.stl` for a unit without the circuit board. Its USB opening is a notch higher up, which the lid closes | 1 | **6** | **100%** |
| `lid.stl`, outside on the bed | 1 | **6** | **100%** |

[`vehicle_health_plate.3mf`](hardware/vehicle_health_plate.3mf) holds the lid and the case for the circuit board, and [`vehicle_health.step`](hardware/vehicle_health.step) is for changing them in a CAD program.

**In a computer simulation** of parts printed like this, these loads were carried. Our goal was 2 times.

| Load | At | How many times over |
|---|---|---|
| 150 N (15 kg) pressed on the middle of the lid by a hand | 75 °C | 2.8 |
| 150 N pressed on the lid near the lights | 75 °C | 2.2 |
| 150 N knock from the side | 75 °C | 2.4 |
| 150 N pull, off its tape | 75 °C | 3.6 |
| 60 N tug at the USB cable | 75 °C | 4.3 |
| 40 N at each end of a cable tie, for 1,000 hours | 60 °C | 2.1 |

These are estimates and not physical tests. The simulation says that a badly printed one could break under some of the 75 °C loads, so tear a test print apart first. Years of heat, sunlight and shaking, and a crash, were not simulated.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

There is also a [PDF to print](docs/wiring_diagram.pdf). There are only two wires to solder:

| From | To |
|---|---|
| Supercapacitor + | XIAO's BAT+ pad, on its underside |
| Supercapacitor − | XIAO's BAT− pad |

Solder them before the radio board covers the pads, and check plus and minus with a meter. The radio board uses D1 to D5 and D8 to D10, so leave those free. D6 and D7 are free. In a hand-wired unit the button on the radio board is the "forget" button. Do not cut the D0 pin here.

### Why it is made like this

- **No cable at the port.** A cable from the diagnostic port runs past the pedals. A Bluetooth adapter needs none.
- **A capacitor and no battery.** When the socket goes off with the key, the capacitor should run the reader for about 50 seconds, enough for the trip's last report. The XIAO's own charger fills it to 4.2 V in about 7 minutes. Both are calculations.
- **Heat.** The capacitor's maker allows 65 °C in use. The top of a dashboard in the sun can get hotter than that, so the reader belongs in the shade. Heat shortens the capacitor's life.

## Circuit board

The pictures of the board are [at the top of this page](#vehicle-health-reader).

The board replaces the hand wiring and makes the case's screws, USB opening and "forget" hole line up. The radio boards are the same bought ones, and the program does not change.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/vehicle_health_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

| In [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| `vehicle_health.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Changing the board in KiCad 9 |
| [`vehicle_health_gerbers.zip`](hardware/pcb/fabrication/vehicle_health_gerbers.zip) | The board maker. Order 2 layers, 1.6 mm, lead-free finish |
| [`vehicle_health_parts_list.csv`](hardware/pcb/fabrication/vehicle_health_parts_list.csv), [`vehicle_health_placement.csv`](hardware/pcb/fabrication/vehicle_health_placement.csv) | Having the small parts fitted. Choose the shop's part numbers yourself |
| [`vehicle_health_schematic.pdf`](hardware/pcb/fabrication/vehicle_health_schematic.pdf), [`vehicle_health_assembly_drawing.pdf`](hardware/pcb/fabrication/vehicle_health_assembly_drawing.pdf) | Building and reviewing |

**Assembly:**

1. Solder C1, C2 and the button, or have the board maker do it.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of 7 pins for the radio board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Bend the supercapacitor's leads down, and lay it on the board **with its plus at the + mark**. Hold it with a drop of silicone. The distance between its leads is our estimate: the slots take 11 to 12.6 mm, so measure yours before you order boards.
5. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined. An empty capacitor looks like a short at first, and the reading then climbs.
6. Cut all pins under the board to 2 mm or less. Lay it in the case and hold it with two **M2 × 5 mm** screws. Longer ones can come through the floor.

The computer found nothing in the way in the case. The heights of the radio board's socket and pins are our estimates and leave 1.5 mm under the lid, so measure a kit first.

## Loading the firmware

The program loads from the Arduino IDE over USB-C, on a table and not in the car. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/vehicle_health`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

| Light | Meaning |
|---|---|
| Green, once at the start | the radio works |
| Red, five times | a fault |
| Blue, every 4 seconds | looking for the adapter, or the car does not answer |
| Green, every 4 seconds | the car answers |

## Putting it together

1. Finish the board, or solder the capacitor's two wires, as above. Load the program and see it on the receiver.
2. Lay the antenna flat along a side wall, away from the capacitor's leads.
3. By hand: stick the stacked radio boards and the capacitor down with foam tape that does not conduct and stands heat. The USB socket faces the opening.
4. Put the lid on and screw it down with the four M2.5 × 12 screws. Stop when they are snug, because they cut into plastic.
5. Plug the USB cable in. It must go in fully and not press on the opening.

## Fitting it in the car

**Do all of this with the car parked and the engine off.**

1. **Find the place.** A shelf or tray in the shade, such as an open tray in the middle console. Not on top of the dashboard, not on an airbag cover, not above the pedals, and not in a closed metal box. The reader must be within a few metres of the diagnostic port.
2. Clean the place, and stick the hook-and-loop tape on it and on the reader's flat base. Where there is a rail or a slot, add a cable tie over the lid. Tighten it by hand only.
3. Put the charger into the 12 V socket. One that goes off with the key is best. If yours stays on, the reader keeps taking a little power, so pull the charger out when the car stands for days.
4. Lay the cable so that it cannot reach the pedals, the steering, the gear lever or the handbrake. Fasten the slack.
5. Push the adapter into the diagnostic port, usually under the dashboard on the driver's side. Sit down and move both feet and all pedals as far as they go. **Nothing may touch the adapter.** If something does, take it out again.
6. Switch the ignition on. Within a minute or two the blue blinks should turn green. The first time, the reader takes the strongest adapter nearby, so do this away from other cars that have one. Then it stays with that one.

**To change the adapter,** hold the FORGET button for 3 seconds with a straightened paper clip, or open the lid of a hand-wired unit and hold the button on its radio board. Blue blinks quickly, and it looks for a new one.

If anything in the car behaves strangely, or a warning light comes on that was not on before, take the adapter out and ask a workshop. Ask the car's maker or dealer whether a plugged-in adapter touches the warranty.

## Testing it

| Do this | It should |
|---|---|
| Ignition on, engine off | blink green, and report `voltage` near 12.4 V |
| Start the engine | report about 13.5 to 14.8 V in most cars, and a climbing `engine_temperature` |
| Compare with the car's gauges and a meter at the battery | be close. If the voltage is off, trust the meter |
| Drive a known distance, park, and switch off | send one more report within a minute, with `trip` close to the distance |
| Park for an hour, then look at the adapter | its light is off. If not, it does not sleep: unplug it when you park |

## Setting it up

Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The reader has its own card there.

| Setting | First value | Meaning |
|---|---|---|
| `period_s` | 300 | Seconds between reports |
| `low_mv` | 11900 | Warn when the car's battery is below this, in millivolts |
| `high_c` | 112 | Warn when the coolant is hotter than this, in °C. Many cars run at 90 to 105 |

| Reading | Meaning |
|---|---|
| `fuel` | tank level in percent, as the car tells it |
| `engine_temperature` | coolant in °C |
| `voltage` | at the diagnostic port, measured by the adapter |
| `fault_codes` | how many confirmed emission-related codes the car has stored |
| `engine_warning` | 1 when the engine light is on |
| `trip` | km of this or the last trip, added up from the speed. A few percent off is normal |
| `alarm` | 1 when `low_mv` or `high_c` is passed |

A value older than 3 minutes is left out, and in a trip's last report one older than 6 minutes. The receiver does not warn when a car goes silent, because it is away most of the time.

You can also change the settings by USB on a table: open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"low_mv": 12000}`. `{"link": "receiver"}` goes back to the home receiver.

It joins again at every start, because it has no battery.

## Limits and cautions

- **Not every car answers.** Many Indian cars from before about 2013 have no standard port, or answer only a few of the questions. Electric cars mostly do not answer these at all.
- **No fault codes does not mean no fault.** It counts only what the car reports through this standard, mostly about emissions, and not brakes, airbags or tyres.
- **The trip stops counting** when the adapter or the car does not answer. A stop of the engine under 5 minutes belongs to the same trip.
- **A cranking or weak car battery** can restart the reader. The capacitor should bridge that once it is full.
- **Privacy.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the vehicle health reader and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 175 x 150 x 85 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This is a proof of concept. A company that takes it further should at least do this:

**Test what is only calculated**
- Try it with several adapters and many cars, petrol, diesel, CNG and hybrid, and watch the car's data bus while it reads.
- Measure the current of car, adapter and reader for a week in a parked car.
- Measure the capacitor's time and life at 40 to 85 °C, and the heat in the places where it is fitted.
- Shake, drop and crash-test the mount, and bake the case.

**Improve**
- Build one unit with its own certified adapter chip that can only listen and ask service 01, low profile and lockable in the port, so that no open Bluetooth adapter stays in the car.
- Keep each trip's report until it is delivered.
- Use a certified radio module, automotive-grade parts, and signed updates by radio.

**Ask a test lab about**
- Electromagnetic compatibility in vehicles (UN R10, AIS-004) and supply disturbances (ISO 7637-2, ISO 16750-2).
- Flammability of parts in a car's cabin (IS 15061 or ISO 3795). Ordinary ASA burns.
- Equipment type approval of the radio by India's WPC, and data protection law for drivers' data.

This list comes from general knowledge of such products. It is a start for that talk, and not a statement of which rules apply.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/vehicle_health`](firmware/vehicle_health) | The program. `car_talk.h` holds every question it can ask, `obd_adapter.h` is the Bluetooth part. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too, and the Bluefruit library that comes with Seeed's boards.
