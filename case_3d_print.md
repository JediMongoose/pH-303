# pH-303: case and 3D prints

The panel, case, keycaps and knobs are 3D-printed. Back to the [README](README.md).

![the case](images/ph303_case_preview.png)

## Panel design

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

## Prints (`3d prints/`)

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

## Construction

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
  hole, two M3 × 8 screws 21.8 mm apart, centre to centre, for a flange of
  about 30 × 18 mm: check your sockets, some have wider-spaced holes).
- **Rear USB = power and data:** the micro-USB breakout (screwed to its
  pedestal with 2 × M2.5 self-tapping screws) sends VCC through the rocker
  to J7-1 and GND to J7-2. A short cut-off micro-USB data cable takes D-
  (white), D+ (green) and GND (black) to the Pico's own USB port, its red
  wire taped off. One cable at the back powers the pH-303, uploads firmware
  and carries the serial monitor (with the switch on).
- **DAC module:** on a pedestal along the rear wall, its jack through a
  7.5 mm hole, held down by the clamp bar with 2 × M2.5 × 10 self-tapping
  screws.
