# Carbon Monoxide Monitor

A small box for the wall that beeps when its sensor reacts to carbon monoxide (CO), the poisonous gas without smell or colour that comes from burning fuel in too little air. It reports by radio too. You can print and build it yourself, to learn from or to develop further. It runs from a battery pack that snaps out to charge from a USB cable.

> [!CAUTION]
> **This is an uncertified proof of concept. It must not replace a certified carbon monoxide alarm.** Nobody has tested it with carbon monoxide. Do not rely on it to protect anybody.
>
> - **Never test it with real carbon monoxide.** That includes engine exhaust, burning charcoal, a smouldering fire and a gas bottle. It kills, and you can't smell it. Such tests belong in a laboratory that is equipped for them. There is a [harmless check of the electronics](#checking-it-without-gas) below.
> - If you burn fuel indoors, buy a certified alarm.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

| Closed | Battery pack tipped out |
|---|---|
| ![The closed monitor: raised vents over the cell, a red test button, and the words CO and PROTOTYPE](docs/images/closed.png) | ![The turning bar set aside and the battery pack tipped out of the case](docs/images/pack_out.png) |

The case is 84 × 101 × 24 mm, and 31 mm at the vents. A turning bar holds the battery pack in.

![Top and bottom of the circuit board, without the two radio boards](docs/images/pcb.png)

![The circuit board with the two radio boards, the buzzer and the plugs](docs/images/pcb_assembled.png)

## If it sounds, or if people feel ill

Behave as if the gas were real, also when you think that it is a false alarm. Headache, dizziness, nausea, weakness and confusion are typical signs, and several people or pets feeling ill at once is a strong one.

1. Get everybody out into fresh air at once. Open doors and windows on the way, and turn off the geyser, stove, heater or generator only if that does not delay you.
2. Call 112 from outside. Say that it may be carbon monoxide. Anybody who feels ill or has fainted needs medical help, also if they feel better outside.
3. Do not go back in until someone qualified has said that you can, and do not use the appliance until it has been checked.

## What it does

- **Beeps by itself**, with or without the receiver. The alarm also runs while the radio is busy.
- **Weighs level and time.** A high level sounds within about a minute, a lower one after 10 or 60 minutes. See [how it decides](#how-it-decides).
- **Reports it** to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass it on to [Boodskap](https://boodskap.io), an IoT platform. It can also report to a LoRaWAN gateway instead.
- **Tests whether its cell is there**, every six hours and after a press of the button. If not, it chirps and reports `sensor_fault`. It tests the wire to the cell's amplifier in the same way.
- **Keeps the alarm on when the battery is low**, and chirps until you charge it. Only its reports stop early.
- **Has a button** that tests the sound, the radio and the cell's connection, and silences an alarm for five minutes. It can't silence a reading of 200 ppm or more.

## What it can't do

- **Measure.** The ppm figure is a cautious estimate from the cell's data sheet. No unit has been calibrated.
- **Notice a worn-out cell.** The self-test shows that a cell is connected. It does **not** show that the cell still reacts to the gas.
- **Work without its pack.** While the pack is out, there is no alarm at all, and nothing sounds to tell you.
- **Tell gases apart.** Cells of this kind also react to some others, such as hydrogen, which inverter batteries give off while they charge, and alcohol vapour. Expect false alarms.
- **Notice cooking gas, natural gas or smoke.**
- **Watch the whole home.** One unit covers one room at best.
- **Wake everybody.** Its beeper is small, and we have not measured how loud it is.
- **Warn in its first five minutes** after the pack goes in, while the cell settles.

## How it fits together

![Cutaway of the carbon monoxide monitor on a wall, with its front taken off: the cell in its vented chamber, the buzzer, the amplifier board and the radio above the battery pack](docs/images/cutaway.png)

![Exploded view of the carbon monoxide monitor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model and show the hand-wired version. A [circuit board](#circuit-board) can take the place of its wiring. Small details on the bought boards are simplified, and wires, screws and the spring contacts are left out. The cutaway leaves out the turning bar too.

## Parts and cost

About **₹3,600** before delivery, if you have a phone charger and cable. Prices were in search results for Indian shops in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| Winsen ME2-CO electrochemical cell, **the 20 mm type and the bare cell, not a module** ([Rajiv Electronics](https://rajivelectronics.com/product/me2-co-electrochemical-carbon-monoxide-sensor)) | 1,003 |
| Microchip MCP6042-I/P, a double amplifier in an 8-pin DIP case. We found no Indian price, so you may have to import it | 150 (est.) |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Push button PBS-110, normally open, 7 mm thread ([FlyRobo](https://www.flyrobo.in/pbs-110-push-button-switch-press-through-green)) | 29 |
| Active buzzer board, 3.3 to 5 V ([Robocraze](https://robocraze.com/products/active-buzzer-module)) | 25 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Metal film resistors, 1 %: 220 Ω, 2 × 10 kΩ, 2 × 100 kΩ, 1 MΩ, 10 MΩ. Ceramic capacitors: 4 × 100 nF | 40 (est.) |
| Prototype board with holes, cut to about 33 × 25 mm, an 8-pin chip socket, and two single pin sockets that fit the cell's pins | 40 (est.) |
| Screws: 3 M2.5 × 8 mm pan head, 4 M2.5 × 8 mm countersunk, 1 M3 × 16 mm pan head | 35 (est.) |
| About 90 g of PETG filament | 105 (est.) |
| Wire, heat-shrink tube, foam and mounting tape, epoxy, 3 wall screws of 4 mm with plugs that suit your wall. Heads at most 7.5 mm wide and 3 mm high | 185 (est.) |
| For the check: a 1000 µF capacitor and one more 100 kΩ resistor | 15 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

With the [circuit board](#circuit-board), leave out the MCP6042, the buzzer board, the loose resistors and capacitors, and the prototype board. Its own parts are in the [parts list](hardware/pcb/fabrication/co_monitor_parts_list.csv). Four M2 × 5 mm screws hold it.

**Why this cell?** Carbon monoxide alarms commonly use electrochemical cells. They need no heating, so a battery lasts long, unlike with a heated MQ-7. A ready, factory-calibrated module (DFRobot SEN0466) was about ₹13,000 in India, and its 5 mA would empty this pack in under two weeks.

## Printing

> [!TIP]
> Measure the cell, the spring contacts, the boards and the battery before you print. Their sellers do not state every size, and we could not open the cell's data sheet to check its pins. If yours differ, change `sensor_d`, `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one.

**Print one pack first and try its latch,** because the way it lets go was calculated and not tried.

PETG, 4 walls, 0.2 mm layers. Not PLA: the battery's charger gets warm and the latch bends often. Nothing should need supports, and the files already lie the right way up. The roof of the vents bridges 23 mm.

| File in [`hardware/stl`](hardware/stl) | Copies | Infill |
|---|---|---|
| `case.stl` | 1 | 25 % |
| `lid.stl` | 1 | 30 % |
| `pack_shell.stl` | 1. **Print and build a second pack**, so that you can swap them | 30 % |
| `pack_cover.stl` | 1, or 2 with a second pack | 60 % |
| `pack_lock.stl`, the turning bar | 1 | 60 % |

[`co_monitor_plate.3mf`](hardware/co_monitor_plate.3mf) holds all five together, set to PETG, and [`co_monitor.step`](hardware/co_monitor.step) is for changing them in a CAD program. The pack is the same as in our other indoor sensors.

> [!IMPORTANT]
> **Use only files whose `case.stl` has four small posts on the floor for a circuit board.** All earlier ones are out of date, also those that said 23:00 India time on 25 December 2026. In those, the holes for the pack cover's screws are missing or too short, and the latch may not let go. Print all parts again and do not mix them.

### Will it hold?

We simulated the printed parts in PETG at 40 °C. The number says how many times the load the part would carry before it gives way. We aimed for at least 2.

| Load | Weakest part | Times |
|---|---|---|
| 2 kg pull at the top of the lid | case | 4.0 |
| 2 kg pull at the pack, bar closed | case / bar | 3.0 / 4.2 |
| 2 kg pull at the pack, bar open | case at the tabs / pack's catch (rough) / pack tabs / pack cover / case at the latch | 2.2 / 2.3 / 2.4 / 2.6 / 3.2 |
| A light pull and its own weight for ten years, bar closed | case / bar | 12 / 16 |

These are computer estimates, not a test, and nothing has been printed. They leave out the screws, the wall and its plugs, falls, wear of the latch, and places hotter than 40 °C. A poor print can be less than half as strong, and then a 2 kg pull at the pack can break the case.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

Also as a [PDF to print](docs/wiring_diagram.pdf).

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| MCP6042 pin 8, pin 4 | 3V3, GND, with 100 nF between the two pins |
| Pin 3 | 3V3 through 1 MΩ. GND through 100 kΩ, with 100 nF beside it |
| Pin 2 | Pin 1 |
| Pin 1 | The cell's C pin, through 220 Ω |
| Pin 5 | Pin 3 through 10 kΩ, and D7 through 10 MΩ |
| Pin 6 | The cell's W pin |
| Pin 7 | Pin 6 through 100 kΩ, with 100 nF beside it |
| Pin 7 | D0 through 10 kΩ, and 100 nF from D0 to GND |
| Buzzer board VCC, GND, I/O | 3V3, GND, D6 |
| Test button | D7 and GND |

W is the working electrode, which some sheets call S, and C is the counter electrode. **Look up which pin is which in the sheet of the cell that you bought.** If they are swapped, the monitor can't notice the gas, and the self-test does not find that mistake.

### Before you join the two boards

> [!IMPORTANT]
> **Cut the XIAO's D0 pin before you plug the XIAO and the radio board together.** The radio board has a 10 kΩ resistor from D0 to 3V3, and a small button from D0 to GND. Joined to D0, they spoil the reading: in clean air D0 sits at about 1.8 V instead of 0.33 V.

1. Solder the battery lead to the BAT pads under the XIAO. The radio board covers them later.
2. Find D0: the first pin on the left with the USB socket at the top. Cut it flush with its black strip, so that it can't enter the radio board. If the strip is not soldered on yet, pull that one pin out of it instead.
3. Solder the wire for D0 to the XIAO itself.
4. Plug the boards together. **Check with a meter, with no battery and no USB, and before anything else is wired to D0:** it must not show about 10 kΩ between D0 and 3V3. If it does, the pin still touches the radio board.

This comes from the maker's circuit drawings, and we have not measured it on a real board. The program tests the connection too, ten seconds after it starts and then again and again. If the pin was not cut, it chirps every minute, reports `sensor_fault` and gives no level.

The radio board uses D1 to D5 and D8 to D10, so leave those free. The currents here are tiny, so clean the solder flux off the amplifier board.

## Circuit board

The pictures of the board are [at the top of this page](#carbon-monoxide-monitor).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures of them are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/co_monitor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

The circuit is the one of the wiring diagram, with these differences:

- Two single amplifiers (MCP6041) take the place of the double MCP6042.
- The buzzer is a 12 mm active 3 V one on the board, switched by a transistor. We do not know whether it is as loud as the buzzer board. It has no light that drains the battery.
- A transistor keeps a reversed battery away from the XIAO.
- **D0 is not joined to the radio board, so don't cut the XIAO's D0 pin.** Never plug the radio board straight onto the XIAO when you use this board.

**To order it,** upload [`co_monitor_gerbers.zip`](hardware/pcb/fabrication/co_monitor_gerbers.zip) to a board maker: 2 layers, 1.6 mm thick, lead-free finish. The maker can also fit the small flat parts, from the [parts list](hardware/pcb/fabrication/co_monitor_parts_list.csv) and the [placement file](hardware/pcb/fabrication/co_monitor_placement.csv). Choose the shop part numbers yourself, and check each part's direction in the maker's preview. The [schematic](hardware/pcb/fabrication/co_monitor_schematic.pdf) and the [assembly drawing](hardware/pcb/fabrication/co_monitor_assembly_drawing.pdf) show the rest. The KiCad 9 project is in [`hardware/pcb`](hardware/pcb).

**To build it:**

1. Solder the small parts, or have the maker do it. Then solder the plugs' sockets and the buzzer by hand, with the buzzer's plus in the square hole, next to the + mark. Order files from before 26 December 2026 have that mark on the wrong side. Clean off the flux, above all round U3 and U4.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on, with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of 7 pins for the LoRa board. Plug it on **face down, with its own small button at the end marked BUTTON next to "LoRa FACE DOWN"**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Before the battery goes near it, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it from USB first, without the battery, and load the program. Then check the battery plug with a meter, plus to +, and plug it in without USB.

| Plug | Type | Goes to |
|---|---|---|
| BATTERY, J1 | JST PH, 2 pins | The spring contacts in the case. Plus to + |
| BUTTON, J2 | JST XH, 2 pins | The test button, either way round |
| CO CELL, J3 | JST XH, 3 pins | The two pin sockets of the cell: W to W, C to C. The middle pin is GND and stays empty |

**In the case,** four posts carry the board, each with an M2 × 5 mm screw. A longer screw comes through the floor. Cut the soldered pins under the board to 2 mm or less. Drive in the three wall screws before you plug in the wires of the cell, so that you can still reach the one beside the board. All other steps of [putting it together](#putting-it-together) stay the same. In the 3D model the board fits without touching anything else.

**Measure before you order:** we have not confirmed the height of the LoRa board's sockets (8.5 mm assumed), the thickness of both radio boards (1.2 mm), the buzzer's pins (7.6 mm apart), or the pin orders of the SS8550 (1 B, 2 E, 3 C) and the MCP6041 (1 out, 2 GND, 3 +in, 4 −in, 5 supply). Compare them with the sheets of the parts that you buy.

## Loading the firmware

The program loads from the Arduino IDE over USB-C, before you close the case. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/co_monitor`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

It beeps once when it starts. If it beeps all the time instead, your buzzer board works the other way round: change `BUZZER_ON` in `config.h` to `HIGH`.

## Checking it without gas

Do this on the table, **before** you plug in the cell. A capacitor and a resistor take its place, so there is no gas. It tests the electronics, the program and the radio. It does **not** show that the cell notices carbon monoxide.

1. Put the 1000 µF capacitor into the cell's two sockets, plus side to W. Connect the battery pack. With a meter, D0 should be at about 0.33 V. If it is at about 1.8 V, D0 is joined to the radio board: see [Wiring](#before-you-join-the-two-boards).
2. Wait six minutes. The receiver shows `co_ppm` 0 and no `sensor_fault`.
3. Connect 100 kΩ from the W socket to GND. After about a minute the alarm sounds, and the receiver shows `co_alarm` and about 220 ppm. The button can't silence it, because that is over 200.
4. Take the resistor away. The alarm ends after three to four minutes.
5. Take the capacitor away too, and press the button. It sounds the alarm for four seconds. About two minutes later the receiver shows `sensor_fault`, and it chirps every minute.

If a step goes differently, do not use the unit until you have found out why. Never try to finish the check with real gas.

## Putting it together

![Inside of the case: the round cell in its own chamber at the back left, the buzzer in front of it, the radio and the amplifier board on the right](docs/images/inside.png)

> [!WARNING]
> **The cell holds acid.** Do not open, solder, drop or squeeze it. If it leaks, wear gloves, keep it off skin and eyes, rinse with plenty of water, and do not use it again. Keep it away from solvents, alcohol, glue fumes and silicone. Do not cover its opening.

1. Let the printed parts and all glue air for a few days before you plug in the cell.
2. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
3. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, and do not solder onto the cell itself.
4. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover, and charge the pack until its light shows that it is full.
5. Solder short wires to the two pin sockets, insulate them, and mark W and C. Lead them through the collar and out under the chamber's side wall.
6. Stick in the amplifier board, the buzzer under its slots, and the radio, or screw in the [circuit board](#circuit-board) in their place. If one of the small posts on the floor is in the way of your own boards, cut it off. Keep the antenna flat along the outer wall, away from the battery and outside the cell's chamber.
7. Do the check above. Then push the sockets onto the cell's pins, W to W, and stand the cell in the collar with its opening up. If it is loose, put a turn of tape round its base.
8. Fit the button into the lid.
9. Screw the case to the wall with all three screws, with the lid still off: two behind the pack, and one beside the amplifier board. Drive them in fully, so that their heads can't press on the battery. Then screw the lid on. Its vents keep the cell from falling out.
10. Screw the bar onto the lid with the M3 × 16 screw, just tight enough that it still turns by hand but does not turn by itself.
11. Turn the bar aside, toward the sound slots. Put the pack's two tabs into the slots, and press the other end in until it clicks. **Turn the bar over the pack.**
12. Pull at the pack and at the lid by hand. Nothing may crack, move or come loose.
13. Press the button in fresh air. After a few minutes the receiver should show 0 ppm and no fault. If the monitor sounds in fresh air for more than ten minutes, take it out of use.

### Where to put it

Carbon monoxide mixes with the air of a room, so the height matters less than the place. Follow the advice that comes with certified alarms. Common points are:

- In a room where fuel burns: on the wall at least 15 cm below the ceiling, above doors and windows, and 1 to 3 m away from the appliance to the side.
- Where people sleep: at the height of their heads in bed.
- Not in a bathroom or in steam, not next to a stove, window, fan or air conditioner, not behind a curtain, and not beside an inverter battery. For a gas geyser in a bathroom, the place is the room outside. The better answer is to have the geyser moved out of the bathroom.
- Where children can't reach it.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The monitor has its own card there.
2. Open the card's settings to give it a name and to change its settings.

It reports every half hour, at once when something changes, and every two minutes during an alarm:

| Name | Meaning |
|---|---|
| `co_alarm` | the alarm is on |
| `sensor_fault` | the cell is missing, its signal goes the wrong way, or the connection to D0 is wrong |
| `co_ppm` | a cautious estimate, up to 1000. Less than 10 is within the circuit's error and shows as 0. Left out during a fault and in the first five minutes |
| `battery_mv`, `battery_low` | its battery |

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 1800 | Time between reports |
| `high_co_ppm` | 50 | Level for the slow alarm, 10 to 400. A lower one makes all three alarms stricter. A higher one can't weaken the two fast ones |

There is no setting that turns the sound off. Change these on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO to a computer, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. Closing the Serial Monitor starts the monitor again, and then it cannot warn for five minutes.

### What the sounds mean

| Sound | Meaning |
|---|---|
| Four beeps, a pause, and again | Carbon monoxide alarm. The same for four seconds after a press of the button is the test |
| A chirp every 10 seconds | An alarm that you have silenced. It sounds again after five minutes, or if the reading doubles or reaches 200 ppm |
| A chirp every minute | The cell is missing or connected wrongly, or the D0 pin was not cut. **Don't count on a warning now** |
| Two chirps every minute | The battery is low |

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"high_co_ppm": 40}`. `{"link": "receiver"}` goes back to the home receiver.

A gateway does not say whether it heard a report, and it limits how often a sensor may send. The home receiver is the better choice here.

## How it decides

The cell gives a tiny current that grows with the level of carbon monoxide. The amplifier turns it into a voltage, and the program reads that every five seconds.

Cells differ. The published figure is 23 nanoamperes for each ppm, give or take 8, and the program assumes the weakest, 15. So a usual cell shows about half as much again as there really is, and the strongest about twice as much. This is on purpose, so that it warns early rather than late. An old or cold cell gives less, which uses up that margin.

| The figure stays at | The alarm sounds after |
|---|---|
| 50 ppm or more | 60 minutes |
| 100 ppm or more | 10 minutes |
| 200 ppm or more | 1 minute |

Time below a level counts back, so a short draught does not start it anew. The alarm ends after three minutes below 35 ppm. The times follow the pattern of the European standard EN 50291, which wants an alarm within 60 to 90 minutes at 50 ppm, 10 to 40 at 100 ppm and 3 at 300 ppm. **That is on paper only.** With a strong cell it may warn sooner than the standard allows, and nobody has tested any of it with gas. Lower levels over a long time can also harm, above all small children, pregnant women and people with heart disease, and this monitor may stay silent then.

For the self-test, the program shifts the voltage on the cell by about 3 mV for half a second. A cell that is there answers with a current. How strongly a real ME2-CO answers is not published. In our simulation the test worked with cells from 1 mF to 500 mF, and a real one still has to confirm it.

To test the connection to D0, the program switches on a weak resistor to GND inside the chip for a tenth of a second. The voltage then falls by a known share, and by less if the radio board's resistor is connected too. During such a fault the program gives no level. It sounds the alarm only for a voltage so high that it would mean a lot of gas either way. A running alarm is never stopped by this test. A real board still has to confirm it too.

## Battery

About **a year** on a charge, by calculation: roughly 3 to 4 mAh a day from about 1500 usable mAh, less what the cell loses by itself. This is not measured. Much depends on your buzzer board: if it has a light that stays on, remove that light, or the pack lasts only weeks. Alarms and a receiver that is out of reach also shorten it. So does a D0 pin that was not cut: the resistor on the radio board then takes about 3.6 mAh a day more, and the charge lasts only about half as long.

**When it chirps twice a minute, swap in a charged second pack at once.** Don't leave the monitor without a pack while one charges. The words "NO PACK = NO ALARM" under the pack are there to remind you. When the pack is empty, the unit goes silent. To take the pack out, turn the bar aside and press the catch at the pack's end toward the pack. Hold the pack, and lift that end. To put one in, tabs in first, then press the other end down until it clicks, and **turn the bar over it again**. Print a part again if it has a crack or white marks. You can also charge the pack in its place.

> [!WARNING]
> - Charge the pack where you can see it, on a hard surface, at room temperature. Its charger board gets warm, so keep the slots open.
> - Do not use a swollen, dented or unprotected cell. If a pack bulges or its cover no longer sits flat, stop using it.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## More cautions

- **Cells wear out.** Write the date on it. The maker's page speaks of seven years, but change it much sooner in a device that nobody has tested. Very dry or very damp air shortens its life.
- **News needs power.** In a power cut the receiver, the Wi-Fi router and the internet box usually go off, and then only the beeps tell you. That is just when a generator may be running.
- **Uploading a new program** has to finish within two minutes, because a watchdog starts the chip again when the alarm program stops. Pressing reset twice avoids that.
- **Privacy.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the carbon monoxide monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 200 x 135 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

It is meant as a starting point that a company can take further. A carbon monoxide alarm is a safety product, so most of that work is testing and approval.

- **Test first, in a gas laboratory:** the response at several levels, and the time to alarm; heat, cold, dry and damp air; hydrogen, alcohol and other gases; drift over months. Then whether the self-test tells good cells from bad ones, the battery life, the loudness and the radio's range.
- **Calibrate every unit** with a certified gas mixture, or use a cell whose own sensitivity is printed on it, as Figaro does with its TGS5141. Correct for temperature.
- **Make failure visible:** count the cell's life down to a fixed end, keep a small reserve that sounds when the pack is taken out, and add a light that shows that it works. Short the cell while there is no power, so that it settles faster.
- **Make it louder,** at least as loud as the standard asks.
- **Electronics and case:** one board with its own certified radio module in place of the two bought radio boards, the amplifier guarded against leakage and radio noise, encryption on the home link, and a flame-retardant plastic such as UL 94 V-0.
- **Look into:** EN 50291-1 (carbon monoxide alarms for homes), EN 50292 (where to put them) and UL 2034. Ask BIS and a test laboratory what applies in India. Also WPC equipment type approval for the radio, BIS registration for the cell (IS 16046 Part 2), UN 38.3 for shipping lithium cells, and the rules for battery and electronic waste. Rules change, so ask for the current list.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/co_monitor`](firmware/co_monitor) | The program. `co_monitor.ino`, `co_watch.h` and `converter.h` are about carbon monoxide. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb`. `pcb/board.py` describes the board, and needs our board kit, which is not in this repository. The KiCad files work without it |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` runs the program against a simulated cell and amplifier |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
