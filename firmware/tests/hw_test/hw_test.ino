// ============================================================================
//  pH-303 hardware test: checks the main board and panel piece by piece.
//
//  Build (as the main firmware):
//    arduino-cli compile --fqbn rp2040:rp2040:rpipico2w:freq=200 firmware/tests/hw_test
//  Open the serial monitor at 115200. Everything also shows on the OLED.
//
//  What it does
//    Keys      each press / release is printed and shown; it lights the LEDs
//              (white keys 1-8: their PART LED; function keys: the step strip)
//    Encoders  turning counts up / down (printed with the count), pushing is a key
//    Pots      their position 0-100 % on the OLED (bars) and printed on change
//    LEDs      at start: all 24 one by one (PART 8 down to 1, then strip S1-S16)
//    Audio     the white keys play notes on the PCM5102A (left and right);
//              ENTER toggles a steady 440 Hz test tone
//    MIDI IN   incoming bytes are printed (and note-ons play)
//    MIDI OUT  every white key sends a note on / off (channel 1)
//
//  Pins as in electronics.md ("Pins (Pico 2 W)").
// ============================================================================
#include <Arduino.h>
#include <Wire.h>
#include <I2S.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---- pins -------------------------------------------------------------------
static const uint8_t ROW_PINS[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };    // R0-R7, read with pull-ups
static const uint8_t COL_PINS[4] = { 9, 8, 10, 11 };              // C0-C3, driven low one at a time
#define MIDI_TX  12
#define MIDI_RX  13
#define OLED_SDA 14
#define OLED_SCL 15
#define I2S_DIN  17
#define I2S_BCK  18          // LCK must be BCK + 1 (GP19)
#define LED_PIN  22
static const uint8_t POT_PINS[3] = { 26, 27, 28 };
static const char *const POT_NAMES[3] = { "CUT OFF", "RESONANCE", "ENV MOD" };

// ---- the matrix: NAMES[column][row] (ph303_board_build.md, section 3) ----------
static const char *const NAMES[4][8] = {
  { "WAVE", "ALT", "A/B", "FUNC", "ENTER", "RUN/STOP", nullptr, nullptr },
  { "KEY 1", "KEY 2", "KEY 3", "KEY 4", "KEY 5", "KEY 6", "KEY 7", "KEY 8" },
  { "DECAY CLK", "DECAY DT", "DECAY push", "ACCENT CLK", "ACCENT DT", "ACCENT push", nullptr, nullptr },
  { "MIX CLK", "MIX DT", "MIX push", "SONG CLK", "SONG DT", "SONG push", nullptr, nullptr },
};
// encoders: column, CLK row (DT = CLK + 1)
static const uint8_t ENC_COL[4] = { 2, 2, 3, 3 };
static const uint8_t ENC_ROW[4] = { 0, 3, 0, 3 };
static const char *const ENC_NAMES[4] = { "DECAY", "ACCENT", "MIX A/B", "SONG" };

// ---- LEDs: the PART LEDs 8 down to 1 = 0-7, then the strip S1-S16 = 8-23 ------
#define NUM_LEDS 24
inline int partLed(int k) { return 7 - k; }        // k = 0 (key 1) .. 7 (key 8)
#define LED_STEP0 8                                // S1 = 8 .. S16 = 23
Adafruit_NeoPixel leds(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_SSD1306 oled(128, 64, &Wire1, -1);
bool oledOk = false;

// ---- shared with core 1 (audio) ---------------------------------------------
volatile float noteHz[2] = { 0, 0 };   // voice per channel side; 0 = silent
volatile bool  testTone = false;

// ---- state ---------------------------------------------------------------------
bool down[4][8], was[4][8];
uint8_t encAB[4];
int encAcc[4], encCount[4];
int potPct[3] = { -1, -1, -1 };
char lastEvent[32] = "press anything";
uint32_t lastDraw = 0;
bool dirty = true;

void event(const char *s) {
  Serial.println(s);
  strncpy(lastEvent, s, sizeof lastEvent - 1);
  dirty = true;
}

void scan() {
  for (int c = 0; c < 4; c++) {
    pinMode(COL_PINS[c], OUTPUT); digitalWrite(COL_PINS[c], LOW);
    delayMicroseconds(8);
    for (int r = 0; r < 8; r++) down[c][r] = !digitalRead(ROW_PINS[r]);
    pinMode(COL_PINS[c], INPUT);
  }
}

// quadrature: a detent is 4 transitions (EC11)
static const int8_t QDEC[16] = { 0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0 };
void encoders() {
  for (int e = 0; e < 4; e++) {
    uint8_t ab = (down[ENC_COL[e]][ENC_ROW[e]] ? 2 : 0) | (down[ENC_COL[e]][ENC_ROW[e] + 1] ? 1 : 0);
    encAcc[e] += QDEC[(encAB[e] << 2) | ab];
    encAB[e] = ab;
    if (abs(encAcc[e]) >= 4) {
      int d = encAcc[e] > 0 ? 1 : -1;
      encAcc[e] = 0;
      encCount[e] += d;
      char b[32]; snprintf(b, sizeof b, "%s %s %d", ENC_NAMES[e], d > 0 ? "+" : "-", encCount[e]);
      event(b);
    }
  }
}

void midiNote(bool on, int note) {
  Serial1.write(on ? 0x90 : 0x80); Serial1.write(note); Serial1.write(on ? 100 : 0);
}

void keys() {
  for (int c = 0; c < 4; c++)
    for (int r = 0; r < 8; r++) {
      if (down[c][r] == was[c][r] || !NAMES[c][r]) continue;
      was[c][r] = down[c][r];
      bool isEncAB = (c >= 2) && (r % 3 != 2);         // CLK / DT: handled as turns, not keys
      if (isEncAB) continue;
      char b[32]; snprintf(b, sizeof b, "%s %s", NAMES[c][r], down[c][r] ? "down" : "up");
      event(b);
      if (c == 1) {                                     // white keys: a note, its PART LED, MIDI out
        static const int SCALE[8] = { 48, 50, 52, 53, 55, 57, 59, 60 };
        int n = SCALE[r];
        noteHz[0] = noteHz[1] = down[c][r] ? 440.0f * powf(2, (n - 69) / 12.0f) : 0;
        leds.setPixelColor(partLed(r), down[c][r] ? leds.Color(0, 80, 0) : 0);
        midiNote(down[c][r], n);
      } else if (c == 0) {                              // function keys: light the strip
        for (int i = 0; i < 16; i++) leds.setPixelColor(LED_STEP0 + i, down[c][r] ? leds.Color(40, 0, 40) : 0);
        if (r == 4 && down[c][r]) testTone = !testTone, event(testTone ? "test tone 440 Hz ON" : "test tone OFF");
      }
      leds.show();
    }
}

void pots() {
  for (int p = 0; p < 3; p++) {
    int v = analogRead(POT_PINS[p]) * 100 / 4095;
    if (abs(v - potPct[p]) >= 2) {
      potPct[p] = v;
      Serial.printf("%s %d %%\n", POT_NAMES[p], v);
      dirty = true;
    }
  }
}

void midiIn() {
  static uint8_t st = 0, d1 = 0; static int n = 0;
  while (Serial1.available()) {
    uint8_t b = Serial1.read();
    Serial.printf("MIDI in %02X\n", b);
    if (b & 0x80) { st = b; n = 0; continue; }
    if ((st & 0xF0) == 0x90 || (st & 0xF0) == 0x80) {
      if (n++ == 0) { d1 = b; continue; }
      n = 0;
      bool on = (st & 0xF0) == 0x90 && b > 0;
      noteHz[0] = noteHz[1] = on ? 440.0f * powf(2, (d1 - 69) / 12.0f) : 0;
      char e[32]; snprintf(e, sizeof e, "MIDI note %d %s", d1, on ? "on" : "off"); event(e);
    }
  }
}

void draw() {
  if (!oledOk) return;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0); oled.print("pH-303 HW TEST");
  oled.setCursor(0, 12); oled.print(lastEvent);
  for (int p = 0; p < 3; p++) {
    int y = 26 + p * 9;
    oled.setCursor(0, y); oled.print(p == 0 ? "CUT" : p == 1 ? "RES" : "ENV");
    oled.drawRect(24, y, 104, 7, SSD1306_WHITE);
    oled.fillRect(25, y + 1, max(0, potPct[p]) * 102 / 100, 5, SSD1306_WHITE);
  }
  oled.setCursor(0, 56);
  oled.printf("%d %d %d %d", encCount[0], encCount[1], encCount[2], encCount[3]);
  oled.display();
}

void setup() {
  Serial.begin(115200);
  for (uint8_t p : ROW_PINS) pinMode(p, INPUT_PULLUP);
  for (uint8_t p : COL_PINS) pinMode(p, INPUT);
  analogReadResolution(12);
  Serial1.setTX(MIDI_TX); Serial1.setRX(MIDI_RX); Serial1.begin(31250);
  Wire1.setSDA(OLED_SDA); Wire1.setSCL(OLED_SCL); Wire1.setClock(400000);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  leds.begin(); leds.setBrightness(40);
  for (int i = 0; i < NUM_LEDS; i++) {                  // the chain in order
    leds.clear(); leds.setPixelColor(i, i >= LED_STEP0 ? leds.Color(0, 120, 0) : leds.Color(120, 0, 120)); leds.show();
    delay(60);
  }
  leds.clear(); leds.show();
  delay(1500);                                          // time to open the serial monitor
  Serial.println("pH-303 hardware test");
  Serial.println(oledOk ? "OLED found at 0x3C" : "OLED NOT FOUND (check J11: GND VCC SCL SDA crossing)");
  scan(); for (int c = 0; c < 4; c++) for (int r = 0; r < 8; r++) was[c][r] = down[c][r];
  for (int e = 0; e < 4; e++) encAB[e] = (down[ENC_COL[e]][ENC_ROW[e]] ? 2 : 0) | (down[ENC_COL[e]][ENC_ROW[e] + 1] ? 1 : 0);
}

void loop() {
  static uint32_t lastScan = 0;
  if (micros() - lastScan >= 1000) {                    // 1 kHz scan: fast enough for the encoders
    lastScan = micros();
    scan(); encoders(); keys();
  }
  static uint32_t lastPot = 0;
  if (millis() - lastPot >= 50) { lastPot = millis(); pots(); }
  midiIn();
  if (dirty && millis() - lastDraw >= 80) { lastDraw = millis(); dirty = false; draw(); }
}

// ---- core 1: audio to the PCM5102A ------------------------------------------
I2S i2s(OUTPUT);
void setup1() {
  i2s.setBCLK(I2S_BCK);
  i2s.setDATA(I2S_DIN);
  i2s.setBitsPerSample(16);
  i2s.begin(48000);
}
void loop1() {
  static float ph = 0, tph = 0;
  float hz = noteHz[0];
  int16_t s = 0;
  if (testTone) {
    tph += 440.0f / 48000.0f; if (tph >= 1) tph -= 1;
    s = (int16_t)(sinf(tph * 6.2831853f) * 16000);
  } else if (hz > 0) {
    ph += hz / 48000.0f; if (ph >= 1) ph -= 1;
    s = (int16_t)((ph * 2 - 1) * 8000);                 // a plain saw
  }
  i2s.write16(s, s);                                    // waits while the buffer is full: paces the loop
}
