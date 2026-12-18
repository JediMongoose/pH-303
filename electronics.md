# pH-303: electronics

Back to the [README](README.md).

One main board on a **145 × 63 mm stripboard** (strips left-right) holds the
Pico, all the matrix diodes, MIDI in and out, the DAC's 5 V filter and
power. Keys, encoders and MIDI sockets are wired into marked pads; the pots,
LEDs, power, DAC and OLED use pin headers J7–J11. There's no reset button:
unplug to restart.

Building the board step by step, with the stripboard drawings (cuts, links,
parts and pads by hole name): [ph303_board_build.md](ph303_board_build.md).
Parts: [BOM.md](BOM.md).

![schematic: every circuit on the board, net-labelled to the Pico pins](images/ph303_schematic.png)

![the stripboard, component side](images/ph303_board_front.png)

## Pins (Pico 2 W)

| GPIO | Use |
|---|---|
| GP0–GP7 | matrix rows R0–R7 (inputs, pulled up) |
| GP8–GP11 | matrix columns (driven low one at a time) |
| GP12 | MIDI out (UART0 TX, through R9 10 Ω to DIN pin 5) |
| GP13 | MIDI in (UART0 RX, from the 6N138) |
| GP14 / GP15 | OLED SDA / SCL (I2C1) |
| GP17 / GP18 / GP19 | I2S to the DAC module: DIN / BCK / LCK |
| GP16, GP20, GP21 | spare |
| GP22 | LED chain data (through 330 Ω) |
| GP26 / GP27 / GP28 | CUT OFF / RESONANCE / ENV MOD pots |
| VSYS | +5 V through a 1N5817 from J7 (the rear USB socket, through the power switch); VBUS isn't used |
| Pico USB port | data from the rear USB socket through a cut micro-USB cable, so one cable powers it, flashes it and carries the serial monitor |

## Key matrix

4 columns × 8 rows, 26 contacts, **every contact has its own diode on the
main board**. On the panel, one leg of each switch joins its column bus and
the other leg has its own wire to the board.

![panel wiring: the panel from the back, key buses, switch wires and the LED chain order](images/ph303_panel_wiring.png)

| Column | Pin | Panel | Rows R0–R7 |
|---|---|---|---|
| C0 | GP9 (pad P40) | function keys | WAVE, ALT, A/B, FUNC, ENTER, RUN/STOP |
| C1 | GP8 (pad O40) | white keys | keys 1–8 |
| C2 | GP10 | DECAY + ACCENT encoders | DECAY CLK, DT, SW, ACCENT CLK, DT, SW |
| C3 | GP11 | MIX + SONG encoders | MIX CLK, DT, SW, SONG CLK, DT, SW |

The board drawings show C0 on GP8 and C1 on GP9; the commons are wired the
other way round, and the firmware follows the wiring (`COL_PINS = { 9, 8,
10, 11 }` in `config.h` and `hw_test`). The firmware turns off
the RP2350's default pull-downs on the column pins, which otherwise make
ghost key presses.

**Encoders are in the matrix too.** Each encoder module's GND pin is the
common of CLK, DT and its push switch, so it goes to its column. **+ goes to
3V3**: it feeds the module's pull-ups so CLK and DT never float into each
other's rows. CLK, DT and SW each get a diode, like the keys. One detent is
one full quadrature cycle.

## Connections to the panel

On the stripboard, the key and encoder groups and MIDI are wire pads, not
headers: each key, encoder pin and MIDI pin has its own marked hole
([ph303_board_build.md](ph303_board_build.md), section 4). J7–J11 are pin headers:

| | Pins (top to bottom) |
|---|---|
| C0, C1 pads | one wire each to the common of a key group |
| encoder groups (4) | 5 holes per encoder module: CLK, DT, SW on strip D, with + (3V3, strip B) and GND (strip A = column C2, strip C = column C3) right above SW. The module's GND pin is its matrix column, not ground |
| J6 MIDI IN pads | DIN pin 4, DIN pin 5. Only these two: they drive the opto-isolator (6N138), which keeps the two devices' grounds apart, so pin 2 stays unconnected |
| MIDI OUT pads (W27, X27, V27) | OUT 5 = DIN pin 5 (R9 10 Ω from GP12), OUT 4 = DIN pin 4 (R10 47 Ω from 3V3), OUT 2 = DIN pin 2 (GND). 3.3 V MIDI as in the MIDI 1.0 spec |
| J7 POWER IN | 1 +5 V (after the power switch), 2 GND |
| J8 POTS | 1 3V3 (pots' top ends), 2 unused, 3 ENV MOD, 4 AGND (pots' bottom ends), 5 RESONANCE, 6 CUT OFF |
| J9 LED CHAIN | 1 GND, 2 DATA, 3 +5 V |
| J10 DAC MODULE | 1 LCK, 2 BCK, 3 GND, 4 DIN, 5 +5 V filtered (VIN) |
| J11 OLED | 1 3V3 (VCC), 2 GND, 3 SDA, 4 SCL. The module's pins run **GND, VCC, SCL, SDA**, so the cable is not straight through: GND → J11-2, VCC → J11-1, SCL → J11-4, SDA → J11-3. Swapping GND and VCC can kill the module |

## Panel plugs

Every panel wire goes through a plug, so the panel (with its keys, knobs,
LEDs and OLED) lifts off the case in one piece.

![wiring harness: the board's pads and headers, then each group pin by pin](images/ph303_harness.png)

- **Headers:** pots (J8), LEDs (J9) and OLED (J11) take a 2.54 mm Dupont
  female housing on the panel cable.
- **Pad groups have an in-line plug:** a short board-side lead (about 8 cm)
  in each pad, crimped with a male Dupont pin, all in one housing; the panel
  harness ends in the matching female housing.

| Plug | Pins | Board pads |
|---|---|---|
| P1 FUNCTION KEYS | 7: C0, WAVE, ALT, A/B, FUNC, ENTER, RUN/STOP | C0 pad + 6 key pads |
| P2 WHITE KEYS | 9: C1, keys 1–8 | C1 pad + 8 key pads |
| P3–P6 ENCODERS | 5 each: CLK, DT, SW, +, GND (= its column) | the 5-hole group of DECAY, ACCENT, MIX A/B, SONG |

- Pin 1 of every housing is marked and each plug labelled: Dupont housings
  are not keyed.
- About 15 cm of slack from each panel group to its plug lets the panel lie
  face down beside the case with everything connected.
- MIDI, audio, USB and power stay inside the case, so they don't need plugs.
- **Cable ties:** 7 tie mounts on the panel's back ribs and 7 on the case
  floor (each a small block with a 4.2 × 2 mm tunnel for a 2.5–3.6 mm tie)
  keep the bundles flat, so nothing pulls on a solder joint.

## DAC module (PCM5102A)

A GY-PCM5102 module: 24-bit stereo, a proper 2 V RMS line level, and none
of the Pico's 3.3 V Wi-Fi noise. The only audio parts on the board are R8
and C10, which clean up its 5 V.

- **Mounting:** along the rear wall on a pedestal, held by a printed clamp,
  its own 3.5 mm jack through the case; 5 wires to J10.
- **SCK** is tied to GND (the chip makes its own clock). Keep SCK and BCK
  apart: a solder bridge between them shorts the bit clock and there's no
  sound.
- **Jumpers on the back (H1L to H4L):** on the module used here, **only H3L
  is bridged**, its middle pad to the **L** side; H1L, H2L and H4L have no
  solder. H3L is XSMT, the mute pin: it needs a steady 3.3 V, or the output
  stays muted. Modules differ, and many need H3L bridged to H instead, so
  measure: with the power on, H3L's middle pad should read about 3.3 V.
  H1L (filter), H2L (de-emphasis) and H4L (format) should read 0 V.
- **5 V filter (R8 10 Ω + C10 470 µF):** the 24 LEDs share the 5 V and their
  current pulses every update; the filter (corner about 34 Hz) keeps that
  off the DAC. The module's GND wire goes to J10-3, not shared with the LED
  chain's GND.
- **Stereo cable:** into a balanced TRS mixer input, a stereo plug makes the
  mixer subtract L from R and cancel everything in the middle. Use a TRS to
  2 × TS (mono) Y-cable into two channels (or a stereo input).
