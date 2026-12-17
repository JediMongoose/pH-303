// ============================================================================
//  pH-303 — hardware configuration (Raspberry Pi Pico 2 W)
//  Pins and wiring: README.md ("Pins", "Key matrix") and
//  ph303_board_build.md.
// ============================================================================
#pragma once
#include <stdint.h>

// ---- Key matrix: 4 columns driven low one at a time, 8 rows with pull-ups ---
//  Every contact has its own diode on the main board. The encoders are in the
//  matrix too: each module's GND pin is its column, CLK / DT / SW are rows.
static const uint8_t COL_PINS[4] = { 9, 8, 10, 11 };            // C0-C3 (as wired: function keys on GP9 / P40, white keys on GP8 / O40)
static const uint8_t ROW_PINS[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };  // R0-R7

enum Key : uint8_t {
  K_NONE = 0,
  K_WAVE, K_ALT, K_AB, K_FUNC, K_ENTER, K_RUN,
  K_PART1, K_PART8 = K_PART1 + 7,                    // white keys 1-8
  K_DECAY_PUSH, K_ACCENT_PUSH, K_MIX_PUSH, K_SONG_PUSH,
  NUM_KEYS
};
#define K_ENC 0xFE                                    // an encoder's CLK or DT contact
// KEYMAP[column][row]
static const uint8_t KEYMAP[4][8] = {
  { K_WAVE, K_ALT, K_AB, K_FUNC, K_ENTER, K_RUN, K_NONE, K_NONE },
  { K_PART1, K_PART1 + 1, K_PART1 + 2, K_PART1 + 3, K_PART1 + 4, K_PART1 + 5, K_PART1 + 6, K_PART1 + 7 },
  { K_ENC, K_ENC, K_DECAY_PUSH, K_ENC, K_ENC, K_ACCENT_PUSH, K_NONE, K_NONE },
  { K_ENC, K_ENC, K_MIX_PUSH,   K_ENC, K_ENC, K_SONG_PUSH,   K_NONE, K_NONE },
};

// ---- EC11 encoder modules ---------------------------------------------------
enum { ENC_DECAY = 0, ENC_ACCENT, ENC_MIX, ENC_SONG, NUM_ENC };
static const uint8_t ENC_COL[NUM_ENC] = { 2, 2, 3, 3 };    // matrix column (the module's GND)
static const uint8_t ENC_ROW[NUM_ENC] = { 0, 3, 0, 3 };    // CLK row; DT is the next row
#define ENC_STEPS_PER_DETENT 4      // quadrature transitions per click
// Set -1 for an encoder that counts backwards (turn it clockwise and watch
// the serial monitor: clockwise should print +1)
static const int8_t ENC_DIR[NUM_ENC] = { 1, 1, 1, 1 };
#define FAST_STEPS       8          // push + turn: 8 steps per click

// ---- Pots (ADC) -------------------------------------------------------------
static const uint8_t POT_PINS[3]   = { 26, 27, 28 };       // CUT OFF, RESONANCE, ENV MOD
// true for a pot that reads backwards (its outer pins the other way round)
static const bool    POT_INVERT[3] = { false, false, false };
// A10K (log) pots: at half a turn the wiper is only ~10-15 % up; potLinear()
// undoes that. POT_A_MID = the reading at 12 o'clock (0..1). 0 = B (linear) pots.
#define POT_TAPER_A      1
#define POT_A_MID        0.15f

// ---- Audio: I2S to the PCM5102A module --------------------------------------
#define I2S_DIN_PIN      17
#define I2S_BCK_PIN      18         // LCK is BCK + 1 = GP19
#define SAMPLE_RATE      48000
#define AUDIO_BLOCK      32         // samples rendered per block (0.67 ms)
#define OUTPUT_GAIN      0.30f      // peaks ~85 % of full scale at VOLUME max (soft-limited above)

// ---- OLED: SSD1306 128 x 64 on I2C1 -----------------------------------------
#define OLED_SDA_PIN     14
#define OLED_SCL_PIN     15
#define OLED_ADDR        0x3C
#define OLED_SH1106      0          // 1 for an SH1106 controller (many 1.3" modules)

// ---- WS2812B LEDs: J9 -> the PART LEDs 8 down to 1, then the STEP strip S1-S16 (last)
#define LED_PIN          22
#define NUM_LEDS         24
#define LED_STEP0        8          // S1 .. S16 = 8 .. 23
inline int partLed(int part) { return 7 - part; }       // part 0 (key 1) .. 7 (key 8) = 7 .. 0
#define LED_LEVEL        0.35f      // overall LED level (0..1): keeps the strip from glaring

// ---- MIDI: UART0, in on GP13, out on GP12 -----------------------------------
#define MIDI_TX_PIN      12
#define MIDI_RX_PIN      13
#define MIDI_CHANNEL     0          // 0 = omni (to the voice the panel has selected); N = voice A on N, B on N+1
#define MIDI_TRANSPOSE_ROOT 60      // while playing, a held MIDI key transposes relative to C4
#define MIDI_CLOCK_OUT   1          // send clock + start / stop on MIDI out while the internal clock runs

// ---- Songs ------------------------------------------------------------------
#define NUM_SONGS        128        // song slots on flash (one file each)
#define NUM_PARTS        8
#define MAX_BARS         8          // bars per part
#define NUM_STEPS        16
#define NAME_LEN         16
#define DEFAULT_NOTE     36         // C2

// The web page over Wi-Fi (web.cpp): 0 = no Wi-Fi at all
#define WEB_ENABLED      1

// Test without the panel: 1 = start playing 2 s after power-up and ignore the pots
// (unconnected pot pins float and would change the sound). Set 0 for normal use.
#define DEMO_AUTOPLAY    0

// Print CPU load etc. on USB serial every 2 s
#define DEBUG_STATS      1

// The voice needs -O2 and 200 MHz to run in real time, and the songs need the
// 2 MB file system:
//   arduino-cli compile --fqbn rp2040:rp2040:rpipico2w:opt=Optimize2,freq=200,flash=4194304_2097152
#if defined(__OPTIMIZE_SIZE__)
#error "Build with -O2: Tools > Optimize > 'Optimize More (-O2)' (FQBN option opt=Optimize2)"
#endif
#if defined(F_CPU) && F_CPU < 200000000
#error "Build at 200 MHz: Tools > CPU Speed > 200 MHz (FQBN option freq=200)"
#endif
