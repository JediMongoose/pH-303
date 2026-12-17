# pH-303: firmware

Back to the [README](README.md).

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
- **MIDI:** in follows MIDI clock and takes notes and CCs (see
  [instructions.md](instructions.md)); out sends clock and start / stop
  while the internal clock runs.
- **Songs:** 128 song slots, one file each (about 4.3 KB) in the 2 MB flash
  file system. Only the playing song and a queued one are in RAM. Edited
  songs are saved while stopped (a flash write pauses the sound).
- **Web page** (`web.cpp`, `web_page.cpp`): how to use it is in
  [instructions.md](instructions.md). `WEB_ENABLED 0` in `config.h` leaves
  Wi-Fi off. Its own network is **`ph303`**, password **`12345678`**: change
  them with `AP_SSID` and `AP_PASS` at the top of `web.cpp` (the password
  needs at least 8 characters). The OLED's info pages (FUNC + ENTER) draw their QR
  codes with Nayuki's QR Code generator (`qrcodegen.c`, MIT licence).
- **Serial monitor** (115200): every key, click and pot move, and the
  processor time per audio block every 2 s ("underruns" stays 0). Commands:
  `p` print the part, `l` list the songs, `s` save now, `w` Wi-Fi / web page
  address, `r` run / stop, `?` help.
- **Settings in `config.h`:** `ENC_DIR` flips an encoder's direction,
  `POT_INVERT` a pot's; `DEMO_AUTOPLAY 1`
  starts playing 2 s after power-up and ignores the pots (for testing
  without the panel); `COL_PINS` gives the matrix column order.

## Hardware test

`firmware/tests/hw_test/` checks the whole machine piece by piece, without
the synth firmware. Build and upload it with the same commands (folder
`firmware/tests/hw_test`), then open the serial monitor at 115200; everything
also shows on the OLED.

- **Keys:** each press and release is printed and shown; white keys light
  their PART LED, function keys the STEP strip.
- **Encoders:** turning counts up and down; pushing is a key.
- **Pots:** their position, 0–100 %, as bars on the OLED.
- **LEDs:** at start, all 24 light one by one.
- **Audio:** the white keys play notes; ENTER toggles a steady 440 Hz test
  tone.
- **MIDI:** incoming bytes are printed (note-ons play); every white key
  sends a note on / off on channel 1.
