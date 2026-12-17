# pH-303

A TB-303-style two-voice acid synth on a Raspberry Pi Pico 2 W.

**pH-303**: small p, capital H (the pH of an acid), with the hyphen, as in
the logo.

Two 303 voices (A and B) play songs of 8 looping parts. The panel is for
playing live: picking parts and songs, and turning the sound. Notes and songs
are written on the built-in web page, over Wi-Fi.

![layout](images/ph303_layout.png)

## Features

- Two 303 voices (a port of Open303), each with its own notes and sound; a
  delay and a plate reverb on sends; stereo out through a PCM5102A DAC.
- 128 songs on flash, each 8 parts of 1–8 bars.
- 14 MX keys, 3 pots, 4 push encoders, a 0.96" OLED, 24 RGB LEDs.
- MIDI in (clock) and MIDI out (clock, start / stop).
- A web page for writing parts, managing songs, editing sounds and backing
  up.
- A 3D-printed panel (4 colours), a one-piece case, multi-colour keycaps and
  knobs, and a hand-built stripboard main board.

## Panel

**240 × 166 mm.** Every key is 22 mm from its neighbours (17.5 mm caps, a
3.5 mm web between the openings), RUN/STOP and ENTER 10 mm further on from
key 8. The columns line up top to bottom: CUT OFF / WAVE / FUNC / key 1,
RESONANCE / A/B / ALT / key 2, and on the right MIX A/B / SONG / ENTER /
RUN/STOP. The six knobs run from the key-1 column to the RUN/STOP column,
37.2 mm apart. The logo sits between the 4-key cluster and the OLED; the
logo, the OLED and the SONG encoder are level with the middle of the
cluster. All text is at least 3.8 mm tall.

**Colours:** default functions in **white**, the ALT layer in **green** (as
the green ALT key; the logo shares it), the FUNC layer in **orange** (as the
orange FN key). There are no ALT / FN row names: the colour says which.

### Knobs

CUT OFF, RESONANCE and ENV MOD are pots. DECAY, ACCENT, MIX A/B and SONG are
push encoders:

| Encoder | Turn | ALT + turn | FUNC + turn |
|---|---|---|---|
| DECAY | decay | TUNING | DRIVE |
| ACCENT | accent | VOLUME | DELAY send |
| MIX A/B | A/B mix | REVERB | FEEDBACK |
| SONG | song list | TEMPO | BARS (the part's length) |

**Push + turn = the same value, 8 × faster** (the OLED shows FAST), in every
layer. There is no speed-based acceleration: one click is always one step
unless pushed. The pots use soft pickup: after a song loads, a pot changes
nothing until it reaches the stored value (the OLED shows which way to
turn). The SUB oscillator and the delay TIME are on the web page.

### Keys

- **Cluster of four, top left:** **WAVE** (saw / square; a sine-wave icon)
  and **A/B** (the voice the panel controls) above **FUNC** (orange) and
  **ALT** (green), the shift keys. The left hand rests on the cluster,
  holding a shift key while the right turns an encoder or presses a white
  key.
- **Keys 1–8 (white keys):** pick parts 1–8 of the loaded song. The change
  happens when the playing part's loop ends.
- **ENTER** (a return-arrow icon): loads the song picked on the OLED, and
  confirms anything else the OLED asks.
- **RUN/STOP** (red keycap): start and stop.
- **FUNC + ALT held at power-up** writes the factory songs 1–8 again.

### Lights

| | Shows |
|---|---|
| **STEP** strip (16 LEDs over the white keys) | the 16 steps of the bar playing: rest off, note dim (voice colour), accent bright, slide a soft glow on to the next step, the step playing white. FUNC + turn SONG: the part's length, 2 LEDs per bar. Hold RUN + turn SONG: the beat |
| **PART** LEDs (one above each white key) | the part playing (bright), a queued one (blinks), parts with notes (dim), empty parts off |

Voice A is green and voice B magenta everywhere: the step strip (in the
colour of the voice the panel controls) and the voice letter on the OLED.

### OLED

A 0.96" SSD1306 (128 × 64, I2C) behind a 22.9 × 12.0 mm window. Every screen
has a small status line at the top (play / stop, voice A/B, the wave, a MIDI
socket icon while MIDI clock drives the tempo, a dot blinking on the beat,
the tempo), one thing large in the middle and one short line or bar at the
bottom. Mock-ups of every screen: `images/oled/oled_screens.png`.

- **Home:** the song name large (its number small above it); at the bottom
  the part playing and a box per bar of its loop (P2 ■■■□); a queued part
  shows as `> P5`, reversed and blinking.
- **Turning a knob:** its name, the value large and a bar, for 2 s; FAST
  when it's pushed in while turning.
- **FUNC / ALT held:** the setting each encoder reaches, with its value.
- **Song list** (turn SONG, ENTER to load), **tempo** (ALT + turn SONG,
  with the beat in the bar) and the **soft pickup** arrow.
- The Wi-Fi address shows at start-up and when Wi-Fi connects.

## Songs and parts

**A song is 8 parts, and a part holds its own notes.** There are no pattern
banks and no pattern / song modes.

- **Song:** a name, tempo, the sounds (both voices) and 8 parts.
- **Part:** 1–8 bars of 16 steps for voice A and voice B (pitch, gate,
  accent, slide). A part loops until another is picked with the white keys.
  An empty part is skipped (its key does nothing).
- **Loading:** turn SONG to scroll the list on the OLED, press ENTER. While
  playing, the song is queued and starts at its part 1 when the playing
  part's loop ends, without stopping the music.
- **Writing:** on the web page (notes, lengths, names, copying parts between
  songs). On the panel, FUNC + turn SONG sets the playing part's length (new
  bars repeat the loop).
- **Saving:** edits are saved while stopped (a flash write pauses the
  sound).
- **Storage:** 128 song slots, one file each (about 4.3 KB) in a 2 MB flash
  file system. Only the playing song and a queued one are in RAM.
- The 8 factory songs are each a different style, each part an energy level
  (voice B joins from part 3).

## Firmware

`firmware/ph303/` is the firmware. Build and upload with the arduino-pico
core (libraries Adafruit NeoPixel and Adafruit GFX):

    arduino-cli compile --fqbn rp2040:rp2040:rpipico2w:opt=Optimize2,freq=200,flash=4194304_2097152 firmware/ph303
    arduino-cli upload -p /dev/ttyACM0 --fqbn rp2040:rp2040:rpipico2w:opt=Optimize2,freq=200,flash=4194304_2097152 firmware/ph303

-O2 and 200 MHz are required (`config.h` stops the build otherwise). The
flash setting ("4MB (Sketch: 2MB, FS: 2MB)") means the first upload wipes
what the Pico's file system held before, then writes the 8 factory songs.

- **Panel:** the 4 × 8 key matrix is scanned at 1 kHz in a timer interrupt,
  with the encoders decoded from the scan. OLED frames go out 32 bytes at a
  time between other work, so a redraw never holds up the panel or MIDI.
- **Sound:** two Open303 voices, drive, a delay and a plate reverb, stereo
  I2S to the PCM5102A at 48 kHz.
- **Reverb:** a small, dark Dattorro-style plate on a send, after the delay
  (the delay's repeats go into it too). One knob (ALT + MIX A/B); the size
  (about 1.5 s) and tone (highs cut above ~5 kHz, lows below ~150 Hz so the
  bass stays dry) are fixed. It runs at half the sample rate and only while
  its level is up or its tail rings. Saved with each song; also MIDI CC 91.
- **MIDI:** in follows MIDI clock; out sends clock and start / stop while
  the internal clock runs.
- **Serial monitor** (115200): every key, click and pot move, and the
  processor time per audio block every 2 s ("underruns" stays 0). Commands:
  `p` print the part, `l` list the songs, `s` save now, `w` Wi-Fi / web page
  address, `r` run / stop, `?` help.
- **Settings in `config.h`:** `ENC_DIR` flips an encoder's direction,
  `POT_INVERT` a pot's; `WEB_ENABLED 0` leaves Wi-Fi off; `DEMO_AUTOPLAY 1`
  starts playing 2 s after power-up and ignores the pots (for testing
  without the panel); `COL_PINS` gives the matrix column order.

### Web page

- **Getting there:** the first time, join the Wi-Fi network **pH-303**
  (password **acid3030**) and the page opens by itself (or go to
  http://192.168.4.1/). In the page's Wi-Fi box, join your own network; from
  then on open **http://ph303.local/** (the address shows on the OLED when it
  connects, and `w` on the serial monitor prints it). If that network can't
  be joined within 20 s, the pH-303 makes its own again.
- **Songs:** the list (playing / queued / not saved yet); Load (queued while
  playing, as on the panel), Rename, Copy, Delete, New song.
- **Parts:** P1–P8 with their lengths; a click edits the part and plays it,
  as the white keys do.
- **Part editor:** the length (empty, 1–8 bars), the bars, and a piano roll
  of 16 steps for the voice picked with A/B, with TIE, ACC and SLIDE rows,
  octave up / down, rotate, copy / paste / clear a bar, and copy / paste a
  whole part (load another song in between to copy parts between songs).
  "follow" keeps the editor on the bar playing. A note clicked in while
  stopped is heard.
- **Sound:** every parameter of the voice picked and the master ones,
  including SUB and delay TIME.
- **Backup:** all songs as one file (`pH-303 songs.bin`) and restoring it
  (which replaces every song), Save now, and the factory songs 1–8.
- Edits go into the song playing at once and are saved as the panel's (while
  stopped). New, Copy, Delete, Restore and the factory songs write to flash
  straight away, so they need the pH-303 stopped: the page says so.

### Test sketches

Plain `rp2040:rp2040:rpipico2w` builds in `firmware/tests/`:

| Sketch | Checks |
|---|---|
| `board_test` | the bare main board, with nothing plugged in |
| `matrix_test` | the key matrix: column pulls and shorts, then every contact by name as it closes |
| `hw_test` | everything piece by piece: keys (white keys play notes and light the PART LEDs), encoders, pots (%), LEDs, OLED, audio (ENTER toggles a 440 Hz tone), MIDI in and out |

## Electronics

One main board on a **145 × 63 mm stripboard** (strips left-right) holds the
Pico, all the matrix diodes, MIDI in and out, the DAC's 5 V filter and
power. Keys, encoders and MIDI sockets are wired into marked pads; the pots,
LEDs, power, DAC and OLED use pin headers J7–J11. There's no reset button:
unplug to restart.

| Drawing | What it shows |
|---|---|
| `images/ph303_schematic.png` | every circuit on the board, net-labelled to the Pico pins |
| `images/ph303_board_front.png` | stripboard, component side: every part, link and panel-wire pad, hole by hole |
| `images/ph303_board_back.png` | stripboard, copper side (mirrored): the 65 track cuts |
| `ph303_board_build.md` | the same as tables: cuts, links, parts and pads by hole name (e.g. G14) |
| `images/ph303_harness.png` | how everything off the board is wired: the board's pads and headers in place, then each group (keys, encoders, pots, LEDs, OLED, DAC, MIDI, power) pin by pin |
| `images/ph303_panel_wiring.png` | the panel from the back: key buses, switch wires, LED chain order |

### Pins (Pico 2 W)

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

### Key matrix

4 columns × 8 rows, 26 contacts, **every contact has its own diode on the
main board**. On the panel, one leg of each switch joins its column bus and
the other leg has its own wire to the board.

| Column | Pin | Panel | Rows R0–R7 |
|---|---|---|---|
| C0 | GP9 (pad P40) | function keys | WAVE, ALT, A/B, FUNC, ENTER, RUN/STOP |
| C1 | GP8 (pad O40) | white keys | keys 1–8 |
| C2 | GP10 | DECAY + ACCENT encoders | DECAY CLK, DT, SW, ACCENT CLK, DT, SW |
| C3 | GP11 | MIX + SONG encoders | MIX CLK, DT, SW, SONG CLK, DT, SW |

The board drawings show C0 on GP8 and C1 on GP9; the commons are wired the
other way round, and the firmware follows the wiring (`COL_PINS = { 9, 8,
10, 11 }` in `config.h`, `hw_test` and `matrix_test`). The firmware turns off
the RP2350's default pull-downs on the column pins, which otherwise make
ghost key presses.

**Encoders are in the matrix too.** Each encoder module's GND pin is the
common of CLK, DT and its push switch, so it goes to its column. **+ goes to
3V3**: it feeds the module's pull-ups so CLK and DT never float into each
other's rows. CLK, DT and SW each get a diode, like the keys. One detent is
one full quadrature cycle.

### Connections to the panel

On the stripboard, the key and encoder groups and MIDI are wire pads, not
headers: each key, encoder pin and MIDI pin has its own marked hole
(`ph303_board_build.md`, section 4). J7–J11 are pin headers:

| | Pins (top to bottom) |
|---|---|
| C0, C1 pads | one wire each to the common of a key group |
| encoder groups (4) | 5 holes per encoder module: CLK, DT, SW on strip D, with + (3V3, strip B) and GND (strip A = column C2, strip C = column C3) right above SW. The module's GND pin is its matrix column, not ground |
| J6 MIDI IN pads | DIN pin 4, DIN pin 5 |
| MIDI OUT pads (W27, X27, V27) | OUT 5 = DIN pin 5 (R9 10 Ω from GP12), OUT 4 = DIN pin 4 (R10 47 Ω from 3V3), OUT 2 = DIN pin 2 (GND). 3.3 V MIDI as in the MIDI 1.0 spec |
| J7 POWER IN | 1 +5 V (after the power switch), 2 GND |
| J8 POTS | 1 3V3 (pots' top ends), 2 unused, 3 ENV MOD, 4 AGND (pots' bottom ends), 5 RESONANCE, 6 CUT OFF |
| J9 LED CHAIN | 1 GND, 2 DATA, 3 +5 V |
| J10 DAC MODULE | 1 LCK, 2 BCK, 3 GND, 4 DIN, 5 +5 V filtered (VIN) |
| J11 OLED | 1 3V3 (VCC), 2 GND, 3 SDA, 4 SCL. The module's pins run **GND, VCC, SCL, SDA**, so the cable is not straight through: GND → J11-2, VCC → J11-1, SCL → J11-4, SDA → J11-3. Swapping GND and VCC can kill the module |

### Panel plugs

Every panel wire goes through a plug, so the panel (with its keys, knobs,
LEDs and OLED) lifts off the case in one piece.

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

### DAC module (PCM5102A)

A GY-PCM5102 module: 24-bit stereo, a proper 2 V RMS line level, and none
of the Pico's 3.3 V Wi-Fi noise. The only audio parts on the board are R8
and C10, which clean up its 5 V.

- **Mounting:** along the rear wall on a pedestal, held by a printed clamp,
  its own 3.5 mm jack through the case; 5 wires to J10.
- **SCK** is tied to GND (the chip makes its own clock). Keep SCK and BCK
  apart: a solder bridge between them shorts the bit clock and there's no
  sound.
- **Jumpers on the back:** FLT = L, DEMP = L, **XSMT = H** (otherwise the
  output stays muted), FMT = L.
- **5 V filter (R8 10 Ω + C10 470 µF):** the 24 LEDs share the 5 V and their
  current pulses every update; the filter (corner about 34 Hz) keeps that
  off the DAC. The module's GND wire goes to J10-3, not shared with the LED
  chain's GND.
- **Stereo cable:** into a balanced TRS mixer input, a stereo plug makes the
  mixer subtract L from R and cancel everything in the middle. Use a TRS to
  2 × TS (mono) Y-cable into two channels (or a stereo input).

### Parts

The whole build's parts (board, panel and case, prints, screws and plugs)
are in `BOM.md`. On the main board:

| Ref | Part | Qty |
|---|---|---|
| D1–D26 | 1N4148 | 26 |
| D27 | 1N5817 (or SR260) Schottky | 1 |
| D28 | 1N4148 (MIDI in) | 1 |
| R4 | 220 Ω | 1 |
| R5 | 1 kΩ | 1 |
| R6 | 10 kΩ | 1 |
| R7 | 330 Ω | 1 |
| R8 | 10 Ω (DAC 5 V filter) | 1 |
| R9 | 10 Ω (MIDI out, pin 5) | 1 |
| R10 | 47 Ω (MIDI out, pin 4) | 1 |
| C4 | 10 nF ceramic | 1 |
| C6–C9 | 100 nF ceramic | 4 |
| C5 | 1000 µF 10 V electrolytic | 1 |
| C10 | 470 µF 10 V electrolytic | 1 |
| U1 | 6N138 + 8-pin DIP socket | 1 |
| | 2 × 20 female headers for the Pico; 2- to 6-pin male headers for J7–J11 | |
| | 145 × 63 mm stripboard, tinned wire for links, insulated hook-up wire | |

Off the board: the PCM5102A module, a 0.96" SSD1306 OLED (I2C), 8 round
WS2812B LED modules (the PART LEDs), 16 LEDs cut from a 144/m WS2812B strip
(the STEP strip), two panel-mount 5-pin DIN sockets, a micro-USB breakout, a
mini rocker switch, 14 MX switches, 3 pots and 4 encoder modules.

## Panel, case and prints

| Folder | What's in it |
|---|---|
| `3d prints/` | the print files (3MF, colours assigned) |
| `images/` | the drawings and the case render; `images/oled/` the OLED screens |
| `firmware/` | the firmware and the test sketches |

### Prints (`3d prints/`)

Printed on a 4-head Snapmaker U1; each 3MF has its colours assigned.

| File | Print |
|---|---|
| `pH-303_panel.3mf` | the panel, face down, 4 colours (black body; white diffusers and default labels; green ALT layer and logo; orange FUNC layer, all in the top 0.6 mm) |
| `pH-303_case.3mf` | the case with its white rear labels |
| `pH-303_keycaps_1_black.3mf` | keys 1–8, WAVE, A/B, ENTER: black, white legends |
| `pH-303_keycaps_2_colour.3mf` | ALT (green), FUNC (orange), RUN/STOP (red), black legends |
| `pH-303_knobs.3mf` | the 7 knobs, black with a white indicator |
| `pH-303_strip_lid.3mf` | the STEP strip's lid |
| `pH-303_audio_clamp.3mf` | the DAC module's clamp bar |

### Construction

- **Flat front:** the panel prints face down, so its front is smooth: only
  the flush inlaid legends, the key openings, the LED windows and the holes.
  Everything that stands out is on the back and prints upward, with no
  separate parts and no support.
- **Key wells:** each key sits in an 18.5 mm opening. Walls 2 mm thick run
  2.5 mm down behind the panel round each group of openings, and a 1.5 mm
  switch plate with a 14.1 mm hole per switch closes the far end, 4.5 mm
  below the front, so the caps sit down in the panel. The switches push in
  from the front and clip under the plate.
- **Keycaps:** the skirt is 1.2 mm longer than the base cap's: a pressed key
  stops 0.8 mm above the switch plate, and at rest the cap's edge is level
  with the front, so the switch can't be seen. Legends are Orbitron Bold,
  3.5 mm tall, inlaid 0.48 mm and printed face down, with 0.8 mm between
  letters; long words become icons or short forms (a sine wave for WAVE,
  FN, ▶ ■ for RUN/STOP).
- **Knobs:** techno style: 16 facets, a chamfered top, fine grip grooves,
  black with a white indicator line across the top and down one facet,
  printed face down. All 20 mm across and 17 mm tall, for the pots (15 mm
  shafts) and the encoders (20 mm shafts), so their tops line up 18 mm
  above the panel, for 6 mm D-shafts.
- **LED windows:** 5.5 mm square windows with a 0.6 mm white diffuser at the
  front. Behind each, a chamber runs to the LED, about 4.6 mm behind the
  diffuser, so the light fills the window. Each PART module sits in a round
  box, resting on its left and right edges (a slot clears the two small
  parts on its LED side: fit the modules with those parts above and below
  the LED). The STEP strip lies in a channel with a chamber per LED, held
  flat by a lid that slides in from the open end (the strip is fed from
  that end).
- **OLED:** the glass sits in a pocket in the panel's back (with a notch for
  the ribbon round its bottom edge) and the PCB is located by 4 printed
  posts through its corner holes, their tips melted over to hold it. Its
  wires are soldered on its back.
- **Ribs:** 7 stiffening ribs on the back, clear of every key well, light
  box, encoder and the OLED, and of the Pico below.
- **Case inside:** 42 mm at the front, 62 mm at the rear, plenty of room for
  the panel wiring. The panel is held by M3 × 10 screws into 5 mm heat-set
  inserts.
- **Main board:** screwed to 4 posts on the case floor with M2.5 × 6
  self-tapping screws through holes drilled at B3, C53, W3 and O51 (marked
  MOUNT on the board drawings).
- **Rear, seen from the back:** POWER, USB, AUDIO, MIDI IN, MIDI OUT, with
  white labels. The MIDI sockets bolt to the outside of the rear wall (16 mm
  hole, two M3 × 8 screws 28 mm apart).
- **Rear USB = power and data:** the micro-USB breakout (screwed to its
  pedestal with 2 × M2.5 self-tapping screws) sends VCC through the rocker
  to J7-1 and GND to J7-2. A short cut-off micro-USB data cable takes D-
  (white), D+ (green) and GND (black) to the Pico's own USB port, its red
  wire taped off. One cable at the back powers the pH-303, uploads firmware
  and carries the serial monitor (with the switch on).
- **DAC module:** on a pedestal along the rear wall, its jack through a
  7.5 mm hole, held down by the clamp bar with 2 × M2.5 × 10 self-tapping
  screws.

## Licence

GPL-3.0 (see `LICENSE`). The synth voice in `firmware/ph303/acid303.h` is a
port of Robin Schmidt's Open303 (MIT licence, notice kept in the file). The
printed labels use Rajdhani and Orbitron (SIL Open Font Licence).
