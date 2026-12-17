// ============================================================================
//  pH-303 bare-board test: for the main board with only its own parts fitted
//  (resistors, capacitors, diodes, links, headers, Pico) and NOTHING plugged
//  in yet: no keys, encoders, pots, LEDs, OLED, DAC, MIDI sockets; the 6N138
//  may be missing.
//
//  Build and upload:
//    arduino-cli compile --fqbn rp2040:rp2040:rpipico2w firmware/tests/board_test
//  Open the serial monitor at 115200 (it waits for it).
//
//  1. Self-test (runs at start; type r to run it again)
//     - every used Pico pin, with the chip's pull-down: reads HIGH = shorted
//       to 3V3 (GP13 is expected HIGH: R5 pulls it up)
//     - with the pull-up: reads LOW = shorted to GND
//     - each pin driven LOW in turn: any other pin that follows = the two are
//       bridged (solder splash, uncut strip, wrong hole)
//     - the matrix: no key contact may look closed with nothing connected
//  2. Live (after the self-test)
//     - touch a short wire from a COLUMN pad (C0-C3) to a key / encoder pad:
//       the key's name is printed. That checks the pad, its diode (and its
//       direction) and the row and column strips, one key at a time.
//     - a   pot pins' ADC readings (touch the pad to 3V3 / AGND: ~100 % / 0 %)
//     - i   I2C scan on the OLED pins (plug the OLED into J11 to try it)
//     - r   run the self-test again
//  The Pico's own LED blinks while it runs.
// ============================================================================
#include <Arduino.h>
#include <Wire.h>

struct Pin { uint8_t gp; const char *name; };
static const Pin PINS[] = {
  {0, "R0 (matrix row)"}, {1, "R1 (matrix row)"}, {2, "R2 (matrix row)"}, {3, "R3 (matrix row)"},
  {4, "R4 (matrix row)"}, {5, "R5 (matrix row)"}, {6, "R6 (matrix row)"}, {7, "R7 (matrix row)"},
  {8, "C0 (matrix col)"}, {9, "C1 (matrix col)"}, {10, "C2 (matrix col)"}, {11, "C3 (matrix col)"},
  {12, "MIDI OUT (via R9)"}, {13, "MIDI IN (R5 pull-up)"},
  {14, "OLED SDA (J11)"}, {15, "OLED SCL (J11)"},
  {17, "DAC DIN (J10)"}, {18, "DAC BCK (J10)"}, {19, "DAC LCK (J10)"},
  {22, "LED data (via R7)"},
  {26, "CUT OFF pot (J8, C7)"}, {27, "RESONANCE pot (J8, C8)"}, {28, "ENV MOD pot (J8, C9)"},
};
static const int NP = sizeof(PINS) / sizeof(PINS[0]);
static const uint8_t EXPECT_HIGH_GP = 13;           // R5 1k to 3V3

static const uint8_t ROW_PINS[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
static const uint8_t COL_PINS[4] = { 8, 9, 10, 11 };
static const char *const NAMES[4][8] = {
  { "WAVE", "ALT", "A/B", "FUNC", "ENTER", "RUN/STOP", nullptr, nullptr },
  { "KEY 1", "KEY 2", "KEY 3", "KEY 4", "KEY 5", "KEY 6", "KEY 7", "KEY 8" },
  { "DECAY CLK", "DECAY DT", "DECAY push", "ACCENT CLK", "ACCENT DT", "ACCENT push", nullptr, nullptr },
  { "MIX CLK", "MIX DT", "MIX push", "SONG CLK", "SONG DT", "SONG push", nullptr, nullptr },
};
static const uint8_t POT_PINS[3] = { 26, 27, 28 };
static const char *const POT_NAMES[3] = { "CUT OFF", "RESONANCE", "ENV MOD" };

static bool bad3v3[NP];                              // pins never to drive (shorted to 3V3)

static void allPull(bool up) {
  for (int i = 0; i < NP; i++) {
    // drive low first: on the RP2350 a pin left high can stick high with only
    // the pull-down on (erratum E9), which would look like a short
    if (!up && !bad3v3[i]) { pinMode(PINS[i].gp, OUTPUT); digitalWrite(PINS[i].gp, LOW); }
  }
  delayMicroseconds(50);
  for (int i = 0; i < NP; i++) pinMode(PINS[i].gp, up ? INPUT_PULLUP : INPUT_PULLDOWN);
  delay(40);                                         // the pot pins have 100 nF on them
}

static int selfTest() {
  int faults = 0;
  Serial.println();
  Serial.println(F("==== pH-303 bare-board self-test ===="));

  // 1. shorts to 3V3
  for (int i = 0; i < NP; i++) bad3v3[i] = false;
  allPull(false);
  Serial.println(F("-- 1. pins with pull-down (expect LOW) --"));
  for (int i = 0; i < NP; i++) {
    bool hi = digitalRead(PINS[i].gp);
    if (PINS[i].gp == EXPECT_HIGH_GP) {
      if (hi) Serial.printf("   ok   GP%-2d %s: HIGH as expected\n", PINS[i].gp, PINS[i].name);
      else { Serial.printf("   FAIL GP%-2d %s: LOW - R5 (1k to 3V3) missing or open?\n", PINS[i].gp, PINS[i].name); faults++; }
    } else if (hi) {
      Serial.printf("   FAIL GP%-2d %s: HIGH - shorted to 3V3 (or 5V!)\n", PINS[i].gp, PINS[i].name);
      bad3v3[i] = true; faults++;
    }
  }

  // 2. shorts to GND
  allPull(true);
  Serial.println(F("-- 2. pins with pull-up (expect HIGH) --"));
  for (int i = 0; i < NP; i++)
    if (!digitalRead(PINS[i].gp)) {
      Serial.printf("   FAIL GP%-2d %s: LOW - shorted to GND\n", PINS[i].gp, PINS[i].name);
      faults++;
    }

  // 3. bridges between pins (also catches a key diode touching a column)
  Serial.println(F("-- 3. each pin driven LOW, the others must stay HIGH --"));
  for (int i = 0; i < NP; i++) {
    if (bad3v3[i]) continue;
    allPull(true);
    pinMode(PINS[i].gp, OUTPUT); digitalWrite(PINS[i].gp, LOW);
    delay(25);
    for (int j = 0; j < NP; j++) {
      if (j == i) continue;
      if (!digitalRead(PINS[j].gp)) {
        bool rowCol = PINS[i].gp >= 8 && PINS[i].gp <= 11 && PINS[j].gp <= 7;
        if (rowCol) {
          const char *k = NAMES[PINS[i].gp - 8][PINS[j].gp];
          Serial.printf("   FAIL C%d -> R%d: \"%s\" looks pressed (its key pad touches the column, or a bridge)\n",
                        PINS[i].gp - 8, PINS[j].gp, k ? k : "unused");
          faults++;
        } else if (j > i) {                          // (a row pulling a column = no diode in between)
          Serial.printf("   FAIL GP%d %s  <->  GP%d %s: bridged\n",
                        PINS[i].gp, PINS[i].name, PINS[j].gp, PINS[j].name);
          faults++;
        }
      }
    }
    pinMode(PINS[i].gp, INPUT_PULLUP);
  }

  // leave the matrix ready for the live scan
  allPull(true);
  for (int c = 0; c < 4; c++) { pinMode(COL_PINS[c], OUTPUT); digitalWrite(COL_PINS[c], HIGH); }

  Serial.println();
  if (faults == 0) Serial.println(F("==== ALL OK: no shorts or bridges found ===="));
  else Serial.printf("==== %d FAULT(S) - see above ====\n", faults);
  Serial.println(F("Live: touch a wire from a column pad (C0-C3) to a key/encoder pad."));
  Serial.println(F("      a = pot ADC readings, i = I2C scan (OLED on J11), r = self-test again"));
  return faults;
}

static bool down[4][8];

static void scanMatrix() {
  for (int c = 0; c < 4; c++) {
    digitalWrite(COL_PINS[c], LOW);
    delayMicroseconds(20);
    for (int r = 0; r < 8; r++) {
      bool d = !digitalRead(ROW_PINS[r]);
      if (d != down[c][r]) {
        down[c][r] = d;
        const char *n = NAMES[c][r];
        Serial.printf("C%d R%d  %-12s %s\n", c, r, n ? n : "(unused)", d ? "CLOSED" : "open");
      }
    }
    digitalWrite(COL_PINS[c], HIGH);
  }
}

static void readPots() {
  for (int p = 0; p < 3; p++) pinMode(POT_PINS[p], INPUT);
  delay(5);
  for (int p = 0; p < 3; p++) {
    int v = analogRead(POT_PINS[p]);
    Serial.printf("   %-9s GP%d: %4d  (%3d %%)\n", POT_NAMES[p], POT_PINS[p], v, v * 100 / 4095);
  }
  Serial.println(F("   (nothing connected = floating, any value; touch the pad to 3V3 or AGND)"));
}

static void i2cScan() {
  Wire1.setSDA(14); Wire1.setSCL(15);
  Wire1.begin();
  int n = 0;
  for (uint8_t a = 1; a < 127; a++) {
    Wire1.beginTransmission(a);
    if (Wire1.endTransmission() == 0) { Serial.printf("   I2C device at 0x%02X%s\n", a, a == 0x3C || a == 0x3D ? " (the OLED)" : ""); n++; }
  }
  if (!n) Serial.println(F("   no I2C devices (normal with no OLED on J11)"));
  Wire1.end();
  pinMode(14, INPUT_PULLUP); pinMode(15, INPUT_PULLUP);
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 15000) { digitalWrite(LED_BUILTIN, (millis() / 100) & 1); }
  delay(300);
  analogReadResolution(12);
  selfTest();
}

void loop() {
  static uint32_t tScan = 0;
  if (millis() - tScan >= 2) { tScan = millis(); scanMatrix(); }
  digitalWrite(LED_BUILTIN, (millis() / 500) & 1);
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == 'r') { selfTest(); memset(down, 0, sizeof(down)); }
    else if (ch == 'a') { readPots(); }
    else if (ch == 'i') { i2cScan(); }
  }
}
