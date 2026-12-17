# pH-303 main board: stripboard build list

Drawings: [schematic](images/ph303_schematic.png) · [component side](images/ph303_board_front.png) · [copper side](images/ph303_board_back.png) · [wiring harness](images/ph303_harness.png) · [panel wiring](images/ph303_panel_wiring.png)

- Board: stripboard, 145 x 63 mm, strips running left-right. Needs **24 strips x 56 holes**.
  Hold it component side up with the strips horizontal. Strip **A** is the top strip, **X** the bottom;
  columns count **1-56 from the left**. A 57th column, if your board has one, stays empty.
- Turned over (copper side), left and right swap: column 1 is then on the right. [The copper-side drawing](images/ph303_board_back.png) is drawn that way.
- Order: cuts, links, the low parts (diodes, resistors, ceramic caps), the DIP socket, the headers,
  the Pico's female headers, the electrolytics, and last the panel wires.

## 1. Track cuts (copper side)

Drawing: [copper side](images/ph303_board_back.png).

67 cuts. Check each one with a meter afterwards: a missed cut is the usual stripboard fault.

| Strip | Cut at columns |
|---|---|
| A | 47 |
| B | 47 |
| D | 3, 6, 9, 12, 15, 18, 21, 24, 27, 30, 33, 36 |
| E | 42 |
| F | 42 |
| G | 4, 7, 10, 13, 16, 19, 22, 25, 42 |
| H | 42 |
| I | 42 |
| J | 42 |
| K | 42 |
| L | 4, 7, 10, 13, 16, 19, 42 |
| M | 42 |
| N | 42 |
| O | 42 |
| P | 42 |
| Q | 42 |
| R | 42, 49 |
| S | 6, 8, 38, 42, 49 |
| T | 8, 15, 42, 47 |
| U | 8, 35, 39, 42, 47 |
| V | 8, 42, 47 |
| W | 37, 42, 47 |
| X | 37, 42, 47, 49 |

Also drill the 4 **mounting holes** at B3, C53 (2 mm toward column 1), W3, O51 with a 2.8 mm drill (for M2.5
self-tapping screws into the posts on the case's base). Each cuts its strip there; nothing on that side is connected.

Also scrape the copper off strips T-X between columns 43 and 46 (under the Pico's antenna).
Copper under the antenna weakens the Wi-Fi.

## 2. Links and wires (component side)

Drawing: [component side](images/ph303_board_front.png).

| From | To | Type | Note |
|---|---|---|---|
| R39 | A38 | insulated wire | C2 up to strip A (DECAY / ACCENT GND pads) |
| S40 | C39 | insulated wire | C3 up to strip C (MIX / SELECT GND pads) |
| B55 | G55 | bare link |  |
| A54 | S54 | insulated wire | +5V to the LED and DAC connectors |
| I49 | B45 | insulated wire | 3V3 to strip B (encoder + pads); round the top of the Pico |
| B37 | S37 | insulated wire | 3V3 from strip B down to strip S (MIDI, OLED) |
| S36 | U36 | bare link |  |
| U40 | U34 | insulated wire | MIDI round the OLED's 3V3 pin |

## 3. Parts

Drawings: [component side](images/ph303_board_front.png) (placement) · [schematic](images/ph303_schematic.png) (circuits).

Diodes and resistors spanning 1-2 holes stand upright (one lead bent back down beside the body); longer ones lie flat. The encoder diodes on strip D lie flat in their own column, 4-18 mm long: keep the bare leads straight and clear of the neighbouring holes.

| Ref | Part | Value | Holes |
|---|---|---|---|
| C4 | ceramic capacitor | 10nF | S13, Q13 |
| C5 | electrolytic | 1000uF 10V | + S52, - V52 |
| C6 | ceramic capacitor | 100nF | A51, B51 |
| C7 | ceramic capacitor | 100nF | N53, L53 |
| C8 | ceramic capacitor | 100nF | M55, L55 |
| C9 | ceramic capacitor | 100nF | K54, L54 |
| C10 | electrolytic | 470uF 10V | + X54, - V54 |
| D1 | diode, upright | 1N4148 (WAVE, row R0) | anode E2, stripe G2 |
| D2 | diode, upright | 1N4148 (KEY 1, row R0) | anode E5, stripe G5 |
| D3 | diode, upright | 1N4148 (ALT, row R1) | anode F8, stripe G8 |
| D4 | diode, upright | 1N4148 (KEY 2, row R1) | anode F11, stripe G11 |
| D5 | diode, upright | 1N4148 (A/B, row R2) | anode H14, stripe G14 |
| D6 | diode, upright | 1N4148 (KEY 3, row R2) | anode H17, stripe G17 |
| D7 | diode, upright | 1N4148 (FUNC, row R3) | anode I20, stripe G20 |
| D8 | diode, upright | 1N4148 (KEY 4, row R3) | anode I23, stripe G23 |
| D9 | diode, upright | 1N4148 (ENTER, row R4) | anode J2, stripe L2 |
| D10 | diode, upright | 1N4148 (KEY 5, row R4) | anode J5, stripe L5 |
| D11 | diode, upright | 1N4148 (RUN/STOP, row R5) | anode K8, stripe L8 |
| D12 | diode, upright | 1N4148 (KEY 6, row R5) | anode K11, stripe L11 |
| D13 | diode, upright | 1N4148 (KEY 7, row R6) | anode M14, stripe L14 |
| D14 | diode, upright | 1N4148 (KEY 8, row R7) | anode N17, stripe L17 |
| D15 | diode, upright | 1N4148 (DEC CLK, row R0) | anode E1, stripe D1 |
| D16 | diode, upright | 1N4148 (DEC DT, row R1) | anode F4, stripe D4 |
| D17 | diode, lying flat | 1N4148 (DEC SW, row R2) | anode H7, stripe D7 |
| D18 | diode, lying flat | 1N4148 (ACC CLK, row R3) | anode I10, stripe D10 |
| D19 | diode, lying flat | 1N4148 (ACC DT, row R4) | anode J13, stripe D13 |
| D20 | diode, lying flat | 1N4148 (ACC SW, row R5) | anode K16, stripe D16 |
| D21 | diode, upright | 1N4148 (MIX CLK, row R0) | anode E19, stripe D19 |
| D22 | diode, upright | 1N4148 (MIX DT, row R1) | anode F22, stripe D22 |
| D23 | diode, lying flat | 1N4148 (MIX SW, row R2) | anode H25, stripe D25 |
| D24 | diode, lying flat | 1N4148 (SEL CLK, row R3) | anode I28, stripe D28 |
| D25 | diode, lying flat | 1N4148 (SEL DT, row R4) | anode J31, stripe D31 |
| D26 | diode, lying flat | 1N4148 (SEL SW, row R5) | anode K34, stripe D34 |
| D27 | diode, lying flat | 1N5817 | anode A53, stripe F53 |
| D28 | diode, upright | 1N4148 | anode U5, stripe T5 |
| J7 | pin header | POWER | pin 1 A50, pin 2 B50 |
| J8 | pin header | POTS | pin 1 I56, pin 2 J56, pin 3 K56, pin 4 L56, pin 5 M56, pin 6 N56 |
| J9 | pin header | LEDS | pin 1 Q55, pin 2 R55, pin 3 S55 |
| J10 | pin header | DAC | pin 1 T56, pin 2 U56, pin 3 V56, pin 4 W56, pin 5 X56 |
| J11 | pin header | OLED | pin 1 U38, pin 2 V38, pin 3 W38, pin 4 X38 |
| PICO | Pico 2 W | Pico 2 W | pin 1 E41, pin 20 X41, pin 21 X48, pin 40 E48 (USB toward strip A) |
| R4 | resistor, upright | 220R | S4, T4 |
| R5 | resistor, upright | 1k | S12, U12 |
| R6 | resistor, upright | 10k | T11, V11 |
| R7 | resistor, upright | 330R | P54, R54 |
| R8 | resistor, lying flat | 10R | S50, X50 |
| R9 | resistor, lying flat | 10R | T31, W31 |
| R10 | resistor, lying flat | 47R | S33, X33 |
| U1 | 8-pin DIP socket | 6N138 | pin 1 S7, pin 8 S10 (notch toward strip R) |

## 4. Panel wires

Drawings: [wiring harness](images/ph303_harness.png) (every panel group, pin by pin) · [panel wiring](images/ph303_panel_wiring.png) (the panel from the back: key buses, LED chain).

Solder each panel wire into its pad hole (or fit a single header pin there and use a crimped lead).

| Pad | Hole | Goes to |
|---|---|---|
| WAVE | G3 | WAVE key (other side to its column) |
| KEY 1 | G6 | KEY 1 key (other side to its column) |
| ALT | G9 | ALT key (other side to its column) |
| KEY 2 | G12 | KEY 2 key (other side to its column) |
| A/B | G15 | A/B key (other side to its column) |
| KEY 3 | G18 | KEY 3 key (other side to its column) |
| FUNC | G21 | FUNC key (other side to its column) |
| KEY 4 | G24 | KEY 4 key (other side to its column) |
| ENTER | L3 | ENTER key (other side to its column) |
| KEY 5 | L6 | KEY 5 key (other side to its column) |
| RUN/STOP | L9 | RUN/STOP key (other side to its column) |
| KEY 6 | L12 | KEY 6 key (other side to its column) |
| KEY 7 | L15 | KEY 7 key (other side to its column) |
| KEY 8 | L18 | KEY 8 key (other side to its column) |
| DEC CLK | D2 | DECAY encoder module CLK pin |
| DEC DT | D5 | DECAY encoder module DT pin |
| DEC SW | D8 | DECAY encoder module SW pin |
| DEC + | B8 | DECAY encoder module + pin |
| DEC GND | A8 | DECAY encoder module GND pin (it is the matrix column, not ground) |
| ACC CLK | D11 | ACCENT encoder module CLK pin |
| ACC DT | D14 | ACCENT encoder module DT pin |
| ACC SW | D17 | ACCENT encoder module SW pin |
| ACC + | B17 | ACCENT encoder module + pin |
| ACC GND | A17 | ACCENT encoder module GND pin (it is the matrix column, not ground) |
| MIX CLK | D20 | MIX encoder module CLK pin |
| MIX DT | D23 | MIX encoder module DT pin |
| MIX SW | D26 | MIX encoder module SW pin |
| MIX + | B26 | MIX encoder module + pin |
| MIX GND | C26 | MIX encoder module GND pin (it is the matrix column, not ground) |
| SEL CLK | D29 | SONG encoder module CLK pin |
| SEL DT | D32 | SONG encoder module DT pin |
| SEL SW | D35 | SONG encoder module SW pin |
| SEL + | B35 | SONG encoder module + pin |
| SEL GND | C35 | SONG encoder module GND pin (it is the matrix column, not ground) |
| C0 | O40 | common of WAVE, ALT, A/B, FUNC, ENTER, RUN/STOP |
| C1 | P40 | common of the 8 white keys |
| DIN 4 | S2 | MIDI IN socket pin 4 |
| DIN 5 | U2 | MIDI IN socket pin 5 |
| OUT 5 | W27 | MIDI OUT socket pin 5 (10R from GP12 on the board); pin 2 to GND |
| OUT 4 | X27 | MIDI OUT socket pin 4 (47R to 3V3 on the board) |
| OUT 2 | V27 | MIDI OUT socket pin 2 (ground / shield; MIDI IN's pin 2 stays unconnected) |

| Header | Pins (top to bottom) |
|---|---|
| J7 POWER | 1 +5 V (after the power switch), 2 GND |
| J8 POTS | 1 3V3 (pots' top ends), 2 not used (ADC_VREF: pull this pin out of the header), 3 ENV MOD wiper, 4 AGND (pots' bottom ends), 5 RESONANCE wiper, 6 CUT OFF wiper |
| J9 LEDS | 1 GND, 2 DATA, 3 +5 V |
| J11 OLED | 1 3V3 (VCC), 2 GND, 3 SDA (GP14), 4 SCL (GP15) |
| J10 DAC | 1 LCK (GP19), 2 BCK (GP18), 3 GND, 4 DIN (GP17), 5 +5 V filtered by R8 + C10 (module VIN); tie the module's SCK to its GND |
