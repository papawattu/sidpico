# SidPico board (rev D)

Carrier board for a Raspberry Pi Pico W or Pico 2 W and one SID chip: a 6581 (12 V) or an 8580 (9 V).
86 x 66 mm, 2 layers, powered from the Pico's USB socket.

![3D mock-up](images/board-3d-front.png)

**Not yet built or tested.** The design passes KiCad's electrical and layout checks, nothing more. Order a small batch first.

## Board revisions

**Only order rev D.** The revision is printed on the back of the board.

| Revision | Status | Why |
|---|---|---|
| **D** | **Current** | Resistors protect the Pico, static protection on the audio jack, test points |
| C | Deprecated, do not order | Nothing between the SID and the Pico, so a failed SID could damage it. No static protection |
| B | Deprecated, do not order | Level shifters that aren't needed, and a 5 V track close to a mounting screw |

The files for B and C are only in the git history. No revision has been built yet.

## Set the jumpers before fitting a SID

| Jumper | 6581 | 8580 |
|---|---|---|
| JP1, 12 V supply | ON | **OFF** |
| JP2, audio load | ON | OFF |
| JP3, filter capacitor 1 | OFF | ON |
| JP4, filter capacitor 2 | OFF | ON |

12 V destroys an 8580. With JP1 off the board supplies 9 V.

## First power-up

1. Leave the SID out. Plug in the Pico with its USB socket at the board edge marked USB.
2. Set the jumpers, connect USB and measure the VDD test point against GND (the same as SID socket pins 28 and 14).
   Expect about 9.0 V (8.5 to 9.6) with JP1 off, or 11.9 V (11.3 to 12.7) with JP1 on.
   An 8580 is specified for 9 V +/-5 % and a 6581 for 12 V +/-5 %, so do not fit the chip if the reading is outside that.
3. The 5V test point and socket pin 25 should both read about 5 V.
4. Disconnect USB, fit the SID with its notch towards the audio jack edge, and reconnect.

## Ordering from PCBWay (turnkey assembly)

[ORDERING.md](ORDERING.md) has full step-by-step instructions. In short:

| Upload | File |
|---|---|
| Gerbers and drill files | `fab/sidpico-gerbers.zip` |
| Parts list (BOM) | `fab/sidpico-parts-list.csv` |
| Placement (centroid) | `fab/sidpico-placement.csv` |

- 2 layers, 1.6 mm FR4, 1 oz copper, lead-free finish (ENIG or lead-free HASL), assembly on the top side only.
- 32 surface-mount parts, plus through-hole sockets and jumper pins. The through-hole parts are in the parts list but not in the placement file.
- The Pico and the SID are not supplied or fitted. The Pico needs header pins soldered on, pointing down.
- U4 must not be washed, so ask for no-clean flux.
- The barrel of J1 overhangs the top board edge by about 2 mm.
- Check part rotations in PCBWay's preview, mainly U4, U5, Q1 and J1.

## Serial debug header (J2)

J2 is three empty holes for a 2.54 mm header, which you solder in if you want it. Connect a **3.3 V** USB serial adapter at 115200 baud:

| J2 | Adapter |
|---|---|
| GND | GND |
| TX (GP0, from the Pico) | RX |
| RX (GP1, to the Pico) | TX |

Never use a 5 V adapter, and leave its power pin unconnected.

## Test points

Bare pads marked 5V, VDD (the SID's 9 V or 12 V), GND, AUD (audio out) and CLK (the SID clock, about 1 MHz while the firmware runs).

To check a board without Wi-Fi or a player, build the firmware with `-DSID_TEST_TONE=ON`. It beeps once a second.

## R11, for sampled sounds on an 8580

R11 is left empty. A 330k 0805 resistor there makes sampled sounds louder on an 8580. Leave it empty for a 6581.

## No level shifters

The Pico drives the SID directly. The SID accepts anything above 2.0 V as high, and its R/W pin is tied to ground, so it never drives 5 V back into the Pico. Don't connect R/W to anything else.

RN1 to RN4 put 330 ohms in each line, which limits the current into the Pico if a SID fails. They reduce the risk but can't guarantee the Pico survives.

## Firmware for a Pico 2 W

Needs Pico SDK 2.x. Use a fresh build directory:

    cmake -DPICO_BOARD=pico2_w ..

## Files

Open `sidpico.kicad_pro` in KiCad 6 or later. `sidpico-schematic.pdf` is the circuit.
The 3D models are simplified and for looks only, so do not design a case from them.
