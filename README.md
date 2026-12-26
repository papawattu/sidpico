# SidPico

Play C64 music on a real SID chip over Wi-Fi. SidPico runs on a Raspberry Pi Pico W or Pico 2 W and works as a network SID device: a player such as ACID64 sends the music over your network, and the Pico writes it to the chip with accurate timing.

![SidPico board, 3D mock-up](hardware/images/board-3d-front.png)

- Works with a 6581 or 8580 SID
- Generates the SID clock, PAL or NTSC, as chosen by the player
- Supports one SID chip; writes only. Players that read registers always get 0

**Status:** the firmware builds for both Picos and its protocol tests pass. The latest firmware and the circuit board have not been tested on real hardware yet.

## Hardware

[`hardware/`](hardware/) has a ready-made board design: KiCad files, plus the Gerbers, parts list and placement file for ordering it assembled. Read [its README](hardware/README.md) before fitting a SID.

### What you're ordering

The current board is **rev D**, made and assembled by PCBWay. Rev B and C are [deprecated](hardware/README.md#board-revisions), so don't order them. The suggested order is 5 bare boards, 2 of them assembled.

| Item | From |
|---|---|
| 5 circuit boards, 86 x 66 mm, 2 layers, green | PCBWay |
| 32 small parts soldered to each assembled board: power supply, audio output, filter capacitors and protection resistors | PCBWay |
| Sockets for the Pico and the SID, the audio jack, 4 jumper headers and 4 jumper caps on each assembled board | PCBWay |
| Raspberry Pi Pico W or Pico 2 W, with header pins | You |
| SID chip, 6581 or 8580 | You |
| USB cable for the Pico, and a 3.5 mm audio cable to an amplifier or powered speakers | You |
| Optional: 3-pin header and a 3.3 V USB serial adapter, for debugging | You |

The Pico and the SID plug in, so there is nothing to solder on an assembled board. The other 3 boards come bare, without parts.

To order, give [`sidpico-order-pack.zip`](hardware/sidpico-order-pack.zip) to whoever is placing the order and have them follow [ORDERING.md](hardware/ORDERING.md). The full parts list is [here](hardware/fab/sidpico-parts-list.csv). The design hasn't been built yet, so treat the first boards as prototypes.

### Before you fit a SID

> **12 V destroys an 8580.** The 6581 needs 12 V and the 8580 needs 9 V. Set the board's jumpers before fitting the chip.

### Wiring your own

Instead of using the board, you can connect:

| Pico | SID signal | SID pin |
|---|---|---|
| GP2 to GP9 | D0 to D7 | 15 to 22 |
| GP10 to GP14 | A0 to A4 | 9 to 13 |
| GP15 | /CS | 8 |
| GP16 | Clock (phi2) | 6 |
| GP17 | /RES | 5 |
| GND | R/W and GND | 7 and 14 |

Put a 330 ohm resistor in each of the 16 signal lines (D0 to D7, A0 to A4, /CS, clock and /RES). It limits the current into the Pico if the SID fails.

No level shifters are needed: the SID accepts the Pico's 3.3 V signals. Always tie R/W to ground, because otherwise the SID could put 5 V on the Pico's pins. The SID also needs 5 V on pin 25, its 9 V or 12 V supply on pin 28, filter capacitors and an audio output stage; see the [schematic](hardware/sidpico-schematic.pdf).

## Build

You need CMake, the Arm GCC toolchain and the [Pico SDK](https://github.com/raspberrypi/pico-sdk) with its submodules. A Pico 2 W needs SDK 2.x. Builds have been checked with SDK 1.5.1 (Pico W) and 2.1.1 (Pico 2 W).

```sh
export PICO_SDK_PATH=/path/to/pico-sdk
export WIFI_SSID='your network'
export WIFI_PASSWORD='your password'

mkdir build && cd build
cmake -DPICO_BOARD=pico_w ..     # or pico2_w
make -j4
```

To check a new board without Wi-Fi or a player, add `-DSID_TEST_TONE=ON`. That build ignores the network and beeps once a second.

Use a separate build directory for each board type. Your Wi-Fi password is stored in the built files, so don't share them.

## Install

1. Hold BOOTSEL while plugging the Pico into USB. It appears as a drive.
2. Copy `sid_pico.uf2` onto it. The Pico restarts and joins your network.

## Play

1. Find the Pico's IP address in your router's device list, or in the serial log (see below).
2. In ACID64, or another player that supports network SID devices, add a device with that address and port **6581**. It reports its name as `SidPi`.
3. Play a tune.

There is no password on the connection, so keep the Pico on a network you trust.

## Troubleshooting

Status messages are on the serial port, not USB: GP0 is TX, 115200 baud, 3.3 V. The board has a place for a serial header, J2.

| Problem | Try |
|---|---|
| Never appears on the network | Check the Wi-Fi name and password. The network must be 2.4 GHz with WPA2. It tries for 30 seconds at power-up and then stops, so unplug it and try again |
| Player can't connect | Check the address and that port 6581 isn't blocked |
| Connects but no sound | Check the SID's supply voltage, its orientation and the jumpers |
| Wrong pitch | Check the PAL/NTSC setting in the player |

## Tests

GitHub runs the tests and builds the firmware for both Picos on every push. The protocol tests also run on a PC without the Pico SDK:

```sh
gcc -Wall -Wextra -fsanitize=address,undefined -Isrc tests/test_sid_server.c src/sid_server.c -o /tmp/test_sid_server && /tmp/test_sid_server
```

## Source

| File | Purpose |
|---|---|
| `src/sid_pico.c` | Start-up, Wi-Fi, TCP server and playback |
| `src/sid_server.c` | Network SID device protocol |
| `src/sidpio.pio` | SID clock and bus timing |
| `hardware/` | Circuit board |

## License

See [LICENSE](LICENSE).
