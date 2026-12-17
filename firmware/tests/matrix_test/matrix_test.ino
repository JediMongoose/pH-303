// pH-303 matrix test: column checks, then every contact printed as it closes / opens.
// Serial 115200. Columns are driven low for only 30 us at a time.
#include <Arduino.h>
static const uint8_t COLS[4] = { 9, 8, 10, 11 };   // as wired: C0 (function keys) on GP9, C1 (white keys) on GP8
static const uint8_t ROWS[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
static const char *NAMES[4][8] = {
  { "WAVE", "ALT", "A/B", "FUNC", "ENTER", "RUN/STOP", "-", "-" },
  { "KEY 1", "KEY 2", "KEY 3", "KEY 4", "KEY 5", "KEY 6", "KEY 7", "KEY 8" },
  { "DECAY CLK", "DECAY DT", "DECAY SW", "ACCENT CLK", "ACCENT DT", "ACCENT SW", "-", "-" },
  { "MIX CLK", "MIX DT", "MIX SW", "SONG CLK", "SONG DT", "SONG SW", "-", "-" } };
static uint8_t state[4];

static void colsIdle() { for (int c = 0; c < 4; c++) { gpio_init(COLS[c]); gpio_disable_pulls(COLS[c]); gpio_put(COLS[c], 0); gpio_set_dir(COLS[c], GPIO_IN); } }

static void checks() {
  Serial.println("\n==== column checks ====");
  colsIdle();
  for (int r = 0; r < 8; r++) { gpio_init(ROWS[r]); gpio_set_dir(ROWS[r], GPIO_IN); gpio_pull_up(ROWS[r]); }
  for (int c = 0; c < 4; c++) {
    gpio_pull_down(COLS[c]); delay(2); bool hiPD = gpio_get(COLS[c]);
    gpio_pull_up(COLS[c]);   delay(2); bool loPU = !gpio_get(COLS[c]);
    gpio_disable_pulls(COLS[c]);
    Serial.printf("C%d (GP%d): with pull-down %s, with pull-up %s\n", c, COLS[c],
      hiPD ? "HIGH (something pulls it up: an encoder resting on a closed contact does, through its 10k)" : "low (ok)",
      loPU ? "LOW (something pulls it down: short to GND?)" : "high (ok)");
  }
  // bridges between columns: drive one low for 30 us, the others with pull-up must stay high
  for (int a = 0; a < 4; a++) {
    for (int b = 0; b < 4; b++) if (b != a) gpio_pull_up(COLS[b]);
    gpio_set_dir(COLS[a], GPIO_OUT); busy_wait_us_32(30);
    uint32_t in = gpio_get_all(); bool self = in & (1u << COLS[a]);
    gpio_set_dir(COLS[a], GPIO_IN);
    if (self) Serial.printf("C%d driven LOW still reads HIGH: hard short to 3V3! (unplug, find it)\n", a);
    for (int b = 0; b < 4; b++) if (b != a && !(in & (1u << COLS[b]))) Serial.printf("C%d and C%d are BRIDGED\n", a, b);
    for (int b = 0; b < 4; b++) gpio_disable_pulls(COLS[b]);
  }
  Serial.println("==== now press keys / turn encoders: each contact prints as it closes and opens ====\n");
}

void setup() {
  Serial.begin(115200);
  uint32_t t = millis(); while (!Serial && millis() - t < 4000) delay(10);
  delay(300);
  checks();
}

void loop() {
  for (int c = 0; c < 4; c++) {
    gpio_set_dir(COLS[c], GPIO_OUT); busy_wait_us_32(30);
    uint32_t in = gpio_get_all();
    gpio_set_dir(COLS[c], GPIO_IN); busy_wait_us_32(30);
    uint8_t r = 0;
    for (int i = 0; i < 8; i++) if (!(in & (1u << ROWS[i]))) r |= 1 << i;
    uint8_t ch = r ^ state[c];
    for (int i = 0; i < 8; i++) if (ch & (1 << i))
      Serial.printf("C%d R%d %-11s %s\n", c, i, NAMES[c][i], (r >> i) & 1 ? "closed" : "open");
    state[c] = r;
  }
  if (Serial.available()) { int ch = Serial.read(); if (ch == 'c') checks(); }
  delay(1);
}
