# pH-303

A TB-303-style two-voice acid synth on a Raspberry Pi Pico 2 W.

Two 303 voices (A and B) play songs of 8 looping parts. The panel is for
playing live: picking parts and songs, and turning the sound. Notes and songs
are written on the built-in web page, over Wi-Fi.

> [!IMPORTANT]
> **Default Wi-Fi network:** `ph303`  
> **Password:** `12345678`  
> **Web page:** http://192.168.4.1/ (or http://ph303.local/ once on your own Wi-Fi)

![the panel](images/ph303_layout.png)

## Features

- Two 303 voices (a port of Open303), each with its own notes and sound; a
  delay and a plate reverb on sends; stereo out through a PCM5102A DAC.
- 128 songs on flash, each 8 parts of 1–8 bars.
- 14 MX keys, 3 pots, 4 push encoders, a 0.96" OLED, 24 RGB LEDs.
- MIDI in (clock, notes, CCs) and MIDI out (clock, start / stop).
- A web page for writing parts, managing songs, editing sounds and backing
  up.
- A 3D-printed panel (4 colours), a one-piece case, multi-colour keycaps and
  knobs, and a hand-built stripboard main board.

## Documentation

| | |
|---|---|
| [instructions.md](instructions.md) | how to play it: keys, knobs, songs and parts, the web page, MIDI |
| [electronics.md](electronics.md) | pins, key matrix, connections, panel plugs, the DAC module |
| [ph303_board_build.md](ph303_board_build.md) | building the main board step by step |
| [case_3d_print.md](case_3d_print.md) | the panel design, the 3D prints and how the case goes together |
| [firmware.md](firmware.md) | building and uploading the firmware, settings, the hardware test |
| [BOM.md](BOM.md) | every part |

![the case](images/ph303_case_preview.png)

![the web page](images/ph303_web.png)

On a phone:

<img src="images/ph303_web_mobile.png" alt="the web page on a phone" width="300">

## Licence

GPL-3.0 (see `LICENSE`). The synth voice in `firmware/ph303/acid303.h` is a
port of Robin Schmidt's Open303 (MIT licence, notice kept in the file). The
printed labels use Rajdhani and Orbitron (SIL Open Font Licence).
