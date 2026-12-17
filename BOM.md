# pH-303: bill of materials

## Main board

| Ref | Part | Qty |
|---|---|---|
| | Raspberry Pi Pico 2 W | 1 |
| | 2 × 20 female headers (Pico socket) | 1 set |
| | Stripboard, 145 × 63 mm | 1 |
| D1–D26, D28 | 1N4148 (matrix diodes, MIDI in) | 27 |
| D27 | 1N5817 (or SR260) Schottky | 1 |
| R4 | 220 Ω | 1 |
| R5 | 1 kΩ | 1 |
| R6 | 10 kΩ | 1 |
| R7 | 330 Ω (LED data) | 1 |
| R8, R9 | 10 Ω (DAC 5 V filter, MIDI out pin 5) | 2 |
| R10 | 47 Ω (MIDI out pin 4; the MIDI spec says 33 Ω, 47 Ω works and is safer on a shorted cable) | 1 |
| C6–C9 | 100 nF ceramic, marked **104** (= 10 × 10⁴ pF) | 4 |
| C4 | 10 nF ceramic, marked **103** (MIDI-in optocoupler decoupling; anything from 10 nF to 1 µF works) | 1 |
| C5 | 1000 µF 10 V electrolytic, printed **1000µF 10V** (16 V or 25 V is fine too); the stripe marks the − lead | 1 |
| C10 | 470 µF 10 V electrolytic, printed **470µF 10V** (6.3 V or 16 V is fine too, up to 8 mm across); the stripe marks the − lead | 1 |
| U1 | 6N138 optocoupler + 8-pin DIP socket | 1 |
| J7–J11 | Male pin headers: 2, 3, 4, 5 and 6 pins | 1 each |

## Panel and case

| Part | Qty |
|---|---|
| MX-style key switches | 14 |
| EC11 encoder modules with push (5-pin) | 4 |
| A10K log pots, M7 bushing | 3 |
| Knobs: 3 with a pointer (pots), 3 plain (encoders) | 6 |
| WS2812B LED modules, round, above the white keys | 8 |
| WS2812B strip, 144 LEDs/m: one 16-LED piece (~11 cm) | 1 |
| 0.96" SSD1306 OLED, 128 × 64, I2C | 1 |
| PCM5102A I2S DAC module (GY-PCM5102, with 3.5 mm jack) | 1 |
| Micro-USB breakout (2 mounting holes): power, and data to the Pico | 1 |
| Short micro-USB data cable, cut: breakout D-/D+/GND to the Pico's USB port | 1 |
| 5-pin DIN socket, panel mount, two-hole flange (MIDI IN, MIDI OUT) | 2 |
| Mini snap-in rocker switch (9 × 15 mm cut-out) | 1 |

## 3D printed

4 filaments: black, white, green, orange. Files in `3d prints/`.

- **Panel:** `pH-303_panel.3mf`.
- **Strip lid:** `pH-303_strip_lid.3mf`.
- **Case:** `pH-303_case.3mf`: walls and floor in one piece, printed upright on its floor (black, white rear labels).
- **Audio module clamp:** `pH-303_audio_clamp.3mf`.
- **Keycaps:** 14. Only the ALT and A/B test caps exist so far; the full set still has to be made.

## Other

| Part | Use | Qty |
|---|---|---|
| M3 heat-set inserts (5 mm hole, 6 mm long) | the panel's 5 screw bosses on the case | 5 |
| M3 × 10 screws | panel to case | 5 |
| M3 × 8 screws | DIN sockets to the rear wall | 4 |
| M3 nuts | DIN sockets | 4 |
| M2.5 self-tapping screws, ~6 mm | USB board to its holder | 2 |
| M2.5 × 10 self-tapping screws | audio module clamp | 2 |
| M2.5 × 6 self-tapping screws | main board to its posts | 4 |
| Rubber feet, 12 mm | base (in its 4 recesses) | 4 |
| Dupont female housings: 1 × 7, 1 × 9, 4 × (1 × 5), 1 × 6, 1 × 3, 1 × 4 | panel side of P1–P6; J8, J9, J11 | 9 |
| Dupont male housings: 1 × 7, 1 × 9, 4 × (1 × 5) | board side of P1–P6 | 6 |

The base, USB, clamp and main-board screw lengths are estimates.
