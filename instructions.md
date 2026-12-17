# pH-303: how it works

A guide to playing the pH-303. Back to the [README](README.md).

> [!IMPORTANT]
> ### Wi-Fi password
>
> | **Network** | **`ph303`** |
> |---|---|
> | **Password** | **`12345678`** |
> | **Web page** | **http://192.168.4.1/** |
>
> On your own Wi-Fi (once you've joined it from the page): **http://ph303.local/**.
> Forgotten? Press **FUNC + ENTER**: the OLED shows all of this, with a QR code.

![the panel](images/ph303_layout.png)

## The idea

The pH-303 has **two 303 voices, A and B**, each with its own notes and its
own sound. They play together, from one clock.

Music is organised in **songs**. A song has a name, a tempo, the sounds of
both voices and **8 parts**. A part is 1–8 bars of 16 steps for both voices,
and it **loops** until you pick another one. Playing live means switching
between parts, turning the knobs and loading the next song.

The panel is for playing. Notes are written on the **web page** (see below).

## Getting started

1. **Connect the audio:** the AUDIO socket at the back is a stereo line
   output. Into a mixer with balanced (TRS) inputs, use a TRS to 2 × TS
   Y-cable into two channels (or a stereo input): a plain stereo cable into
   one balanced input cancels the sound.
2. **Power:** plug a USB cable into the USB socket at the back and switch
   POWER on. The OLED's snow tunes in to the pH-303 logo, which then
   dissolves into the home screen with
   song 1.
3. **Press RUN/STOP.** Song 1 plays from its part 1.
4. **Press the white keys 1–8** to switch parts.
5. **To write notes:** join the Wi-Fi network **`ph303`**, password
   **`12345678`**, and see [the web page](#the-web-page).

Eight factory songs come with it, each a different style. Both voices play
from part 1, and each part is a step up in energy, to full on at part 8.

## Keys

| Key | What it does |
|---|---|
| **RUN/STOP** (red) | start / stop |
| **1–8** (white keys) | pick a part. While playing, the new part starts when the playing part's loop ends; its PART LED blinks until then. Empty parts do nothing |
| **A/B** | which voice the panel controls (shown on the OLED and in the STEP strip's colour: A green, B magenta) |
| **WAVE** | saw / square for that voice |
| **ENTER** | load the song picked in the song list |
| **FUNC + ENTER** | the info pages: Wi-Fi, system and about (see [Lights and screen](#lights-and-screen)); again, or any other key, closes them |
| **FUNC** (orange) | hold: the knobs reach the orange settings |
| **ALT** (green) | hold: the knobs reach the green settings |

## Knobs

The three **pots** are the voice's filter: **CUT OFF**, **RESONANCE** and
**ENV MOD**. They act on the voice picked with A/B.

The four **encoders** turn endlessly. Each has three jobs: plain turn,
**ALT + turn** (green labels) and **FUNC + turn** (orange labels):

| Encoder | Turn | ALT + turn | FUNC + turn |
|---|---|---|---|
| DECAY | decay | TUNING | DRIVE |
| ACCENT | accent | VOLUME (master) | DELAY send |
| MIX A/B | the balance between A and B (both full in the middle) | REVERB | delay FEEDBACK |
| SONG | the song list | TEMPO | BARS: the playing part's length |

- **Push and turn** any encoder to move 8 × faster (the OLED shows FAST).
- Turning a knob shows its name and value on the OLED for 2 s.
- The pots, DECAY, ACCENT, TUNING, DRIVE, the delay send and WAVE belong
  to the voice picked with A/B; VOLUME, the A/B mix, the reverb, the delay
  feedback and the tempo are shared.

**Soft pickup:** after you switch voice or load a song, a pot does nothing
until it reaches the value the sound already has, so the sound doesn't jump.
The OLED shows an arrow (which way to turn) and the value to reach.

## Songs

- **Pick a song:** turn SONG. The list opens on the OLED (number and name).
  Press **ENTER** to load the song picked.
- **While playing,** the new song is queued (the OLED shows it) and starts
  at its part 1 when the playing part's loop ends, without stopping the
  music.
- **Tempo:** ALT + turn SONG. The OLED shows the tempo large, with the beat.
- **Part length:** FUNC + turn SONG sets the playing part's length, 1–8
  bars. New bars repeat the loop; the STEP strip shows the length, 2 LEDs
  per bar.

## Saving

Changes to a song (its sounds, tempo and part lengths) are saved to flash
automatically **while stopped**. VOLUME and the A/B mix aren't part of a
song: they stay where you set them. Saving pauses the sound for a moment,
so it never happens while playing: to keep a change, stop.

**Factory songs:** hold **FUNC + ALT** while switching on to write the
factory songs 1–8 again (your other songs stay). This also brings in a newer
firmware's factory songs.

## Lights and screen

| | Shows |
|---|---|
| **STEP** strip | the 16 steps of the bar playing, in the colour of the voice the panel controls: rest off, note dim, accent bright, slide a soft glow on to the next step, the step playing white |
| **PART** LEDs | the part playing (bright), a queued part (blinking), parts with notes (dim), empty parts off |
| **OLED** | the top line: play / stop, voice A/B, the wave, a MIDI icon when MIDI clock drives the tempo, a dot on the beat, the tempo |

The home screen shows the song's name large, and at the bottom the part
playing with a box per bar of its loop (P2 ■■■□). A queued part shows as
`> P5`, blinking.

**Info pages:** **FUNC + ENTER** opens three pages; **ENTER** or turning
**SONG** goes to the next one (the dots at the top right show which), and
FUNC + ENTER again or any other key closes them (they also close after 30 s).

| Page | Shows |
|---|---|
| **Wi-Fi** | the network, its password (on its own network) and the web page's address, next to a QR code: a phone camera joins the network, or, on your Wi-Fi, opens the page |
| **System** | the sound engine's processor load (average and peak), audio dropouts (should stay 0), free RAM, flash used by the songs, how long it's been on, and the chip's temperature |
| **About** | a QR code to the pH-303's GitHub page: the code, these docs and updates |

![the OLED screens](images/oled/oled_screens.png)

## The web page

Notes, parts and songs are written on the web page, from a phone or a
computer.

> [!IMPORTANT]
> ### Wi-Fi password
>
> | **Network** | **`ph303`** |
> |---|---|
> | **Password** | **`12345678`** |
> | **Web page** | **http://192.168.4.1/** |
>
> On your own Wi-Fi (once you've joined it from the page): **http://ph303.local/**.
> Forgotten? Press **FUNC + ENTER**: the OLED shows all of this, with a QR code.

![the web page](images/ph303_web.png)

On a phone:

<img src="images/ph303_web_mobile.png" alt="the web page on a phone" width="300">

1. **The first time:** join the Wi-Fi network **`ph303`** (password
   **`12345678`**). The page opens by itself; if not, go to
   http://192.168.4.1/.
2. **Your own Wi-Fi (optional):** in the page's Wi-Fi box, join your own
   network. From then on, open **http://ph303.local/** from any device on
   that network (the address also shows on the OLED when it connects). If
   your network can't be found within 20 s, the pH-303 makes its own
   network again.
3. **Lost the address?** Press **FUNC + ENTER**. The OLED shows the
   network, the password (on its own network) and the address, next to a
   QR code: point a phone's camera at it to join its own network, or, on
   your Wi-Fi, to open the page.

On the page:

- **Songs:** load (queued while playing, as on the panel), rename, copy,
  delete, and start a new song.
- **Parts:** P1–P8 with their lengths. Clicking a part edits it and plays
  it, as the white keys do.
- **Part editor:** a piano roll of 16 steps for the voice picked with A/B,
  with TIE, ACCENT and SLIDE rows. Set the length (empty, 1–8 bars) and
  move between bars; shift notes an octave, rotate them, copy / paste /
  clear a bar, and copy / paste a whole part (load another song in between
  to copy a part to it). "follow" keeps the editor on the bar playing. A
  note clicked in while stopped is heard.
- **Sound:** every setting of each voice and the master ones, including
  the SUB oscillator and the delay TIME, which the panel doesn't reach.
- **Backup:** download all songs as one file (`pH-303 songs.bin`), restore
  it (this replaces every song), save now, and the factory songs.

Edits go into the song playing at once. New, Copy, Delete, Restore and the
factory songs write to flash straight away, so they need the pH-303
stopped: the page says so.

## MIDI

- **MIDI IN:**
  - **Clock:** Start, Stop, Continue and Clock from another device run the
    pH-303 at that device's tempo (a MIDI icon shows on the OLED).
  - **Notes:** while stopped, notes play the voice picked with A/B (velocity
    100 or more is an accent; overlapping notes slide). While playing, a
    held key transposes the song relative to middle C (up to 2 octaves
    either way).
  - **Controllers:** CC 74 cut off, 71 resonance, 75 env mod, 72 decay,
    76 accent, 70 wave, 7 volume, 8 A/B mix, 77 drive, 78 delay send,
    79 delay time, 80 feedback, 81 sub oscillator, 91 reverb; 120 / 123 all
    notes off.
- **MIDI OUT:** clock and start / stop while the pH-303 runs on its own
  clock, so other gear follows it.

## If something's wrong

- **No sound:** check VOLUME (ALT + turn ACCENT) and the A/B mix (turn
  MIX A/B: both voices full in the middle), and that a song is playing.
- **A pot does nothing:** it's waiting for soft pickup; turn it towards the
  arrow on the OLED.
- **A new part or song doesn't start:** it's queued until the playing
  part's loop ends (its LED or the OLED blinks).
- **Changes lost after switching off:** songs save only while stopped; stop
  before switching off.
- **The web page doesn't open:** check you're on the pH-303's network (or
  your own, for ph303.local); the OLED shows the address when Wi-Fi
  connects.
- To restart, switch off and on again (there's no reset button).
