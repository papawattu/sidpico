# SidPico board (rev B)

Carrier board for a Raspberry Pi Pico W or Pico 2 W and one SID chip: a 6581 (12 V) or an 8580 (9 V).
86 x 66 mm, 2 layers, powered from the Pico's USB socket.

![3D mock-up](images/board-3d-front.png)

**Not yet built or tested.** The design passes KiCad's electrical and layout checks, nothing more. Order a small batch first.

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
2. Set the jumpers, connect USB and measure SID socket pin 28 against pin 14.
   Expect about 9.0 V (8.5 to 9.6) with JP1 off, or 11.9 V (11.3 to 12.7) with JP1 on.
   An 8580 is specified for 9 V +/-5 % and a 6581 for 12 V +/-5 %, so do not fit the chip if the reading is outside that.
3. Pin 25 should read about 5 V.
4. Disconnect USB, fit the SID with its notch towards the audio jack edge, and reconnect.

## Ordering from PCBWay (turnkey assembly)

| Upload | File |
|---|---|
| Gerbers and drill files | `fab/sidpico-gerbers.zip` |
| Parts list (BOM) | `fab/sidpico-parts-list.csv` |
| Placement (centroid) | `fab/sidpico-placement.csv` |

- 2 layers, 1.6 mm FR4, 1 oz copper, lead-free finish (ENIG or lead-free HASL), assembly on the top side only.
- 31 surface-mount parts, plus through-hole sockets and jumper pins. The through-hole parts are in the parts list but not in the placement file.
- The Pico and the SID are not supplied or fitted. The Pico needs header pins soldered on, pointing down.
- U4 must not be washed, so ask for no-clean flux.
- The barrel of J1 overhangs the top board edge by about 2 mm.
- Check part rotations in PCBWay's preview, mainly U2, U3, U4, U5, Q1 and J1.

## Firmware for a Pico 2 W

Needs Pico SDK 2.x. Use a fresh build directory:

    cmake -DPICO_BOARD=pico2_w ..

## Files

Open `sidpico.kicad_pro` in KiCad 6 or later. `sidpico-schematic.pdf` is the circuit.
The 3D models are simplified and for looks only, so do not design a case from them.
