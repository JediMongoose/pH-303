// ============================================================================
//  OLED driver: the picture is drawn into a canvas in RAM; when it differs
//  from what is on the glass it is sent 32 bytes at a time, one piece per
//  pass of the main loop (~0.8 ms each at 400 kHz), so a whole frame (~25 ms)
//  never holds up the panel, the LEDs or MIDI.
// ============================================================================
#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "oled.h"

GFXcanvas1 oled(128, 64);

static bool     present = false;
static uint8_t  shown[1024];          // what is on the glass (SSD1306 page layout)
static uint8_t  tx[1024];             // the frame being sent
static int      txPos = -1;           // next byte to send, -1 = idle
static bool     firstFrame = true;

static bool cmds(const uint8_t *c, int n) {
  Wire1.beginTransmission(OLED_ADDR);
  Wire1.write(0x00);                  // control byte: commands
  for (int i = 0; i < n; i++) Wire1.write(c[i]);
  return Wire1.endTransmission() == 0;
}

void oledSetup() {
  Wire1.setSDA(OLED_SDA_PIN);
  Wire1.setSCL(OLED_SCL_PIN);
  Wire1.setClock(400000);
  Wire1.begin();
  static const uint8_t INIT[] = {
    0xAE,             // display off
    0xD5, 0x80,       // clock
    0xA8, 0x3F,       // 64 rows
    0xD3, 0x00,       // no offset
    0x40,             // start line 0
    0x8D, 0x14,       // charge pump on
    0x20, 0x00,       // horizontal addressing
    0xA1, 0xC8,       // flip: pins at the top of the module (as mounted)
    0xDA, 0x12,       // COM pins
    0x81, 0xCF,       // contrast
    0xD9, 0xF1,       // pre-charge
    0xDB, 0x40,       // VCOM detect
    0xA4, 0xA6,       // show RAM, not inverted
  };                  // stays off: its RAM is random snow until a frame is sent (oledPower)
  present = cmds(INIT, sizeof INIT);
  memset(shown, 0, sizeof shown);
  Serial.println(present ? "oled: found" : "oled: NOT FOUND (check J11 and the address)");
}

bool oledPresent() { return present; }

void oledPower(bool on) { uint8_t c = on ? 0xAF : 0xAE; if (present) cmds(&c, 1); }
void oledBright(float b) {            // contrast, and the pre-charge time with it: contrast alone barely dims
  b = constrain(b, 0.0f, 1.0f);
  uint8_t c[4] = { 0x81, (uint8_t)(b * 0xCF), 0xD9, (uint8_t)(((1 + (int)(b * 14)) << 4) | 1) };
  if (present) cmds(c, 4);
}

void oledShowNow() {                  // send the canvas now (blocking, ~25 ms)
  while (oledBusy()) oledPump();
  firstFrame = true;
  oledShow();
  while (oledBusy()) oledPump();
}
bool oledBusy() { return txPos >= 0; }

// canvas (row-major, 1 bit per pixel, MSB first) -> SSD1306 pages
static void toPages(uint8_t *out) {
  const uint8_t *b = oled.getBuffer();
  for (int page = 0; page < 8; page++)
    for (int x = 0; x < 128; x++) {
      uint8_t v = 0, mask = 0x80 >> (x & 7);
      const uint8_t *col = b + page * 8 * 16 + (x >> 3);
      for (int bit = 0; bit < 8; bit++) if (col[bit * 16] & mask) v |= 1 << bit;
      out[page * 128 + x] = v;
    }
}

void oledShow() {
  if (!present || txPos >= 0) return;
  toPages(tx);
  if (!firstFrame && memcmp(tx, shown, sizeof tx) == 0) return;   // nothing changed
  firstFrame = false;
#if OLED_SH1106
  txPos = 0;                          // SH1106: page by page (see oledPump)
#else
  static const uint8_t WIN[] = { 0x21, 0, 127, 0x22, 0, 7 };       // the whole screen
  if (!cmds(WIN, sizeof WIN)) return;
  txPos = 0;
#endif
}

void oledPump() {
  if (txPos < 0) return;
#if OLED_SH1106
  if ((txPos & 127) == 0) {           // no horizontal addressing: set the page and column 2
    uint8_t c[] = { (uint8_t)(0xB0 + (txPos >> 7)), 0x02, 0x10 };
    cmds(c, 3);
  }
#endif
  Wire1.beginTransmission(OLED_ADDR);
  Wire1.write(0x40);                  // control byte: data
  for (int i = 0; i < 32; i++) Wire1.write(tx[txPos + i]);
  Wire1.endTransmission();
  txPos += 32;
  if (txPos >= 1024) { memcpy(shown, tx, sizeof shown); txPos = -1; }
}

// ---------------------------------------------------------------- drawing
void oGlyphK(int x, int y, char c, int k, bool lit);
int oTextW(const char *s, int k) { return (int)strlen(s) * 6 * k - k; }

static bool keepCase = false;

int oTextAs(int x, int y, const char *s, int k, bool lit) {   // as written: network names and passwords
  keepCase = true;
  x = oText(x, y, s, k, lit);
  keepCase = false;
  return x;
}

int oText(int x, int y, const char *s, int k, bool lit) {
  for (; *s; s++) {
    char c = *s;
    if (!keepCase && (c == '^' || c == '~' || c == '*' || c == '@')) oGlyphK(x, y, c, k, lit);
    else {
      if (!keepCase && c >= 'a' && c <= 'z') c -= 32;   // the font's capitals, as in the mock-ups
      oled.drawChar(x, y, c, lit, lit, k);         // colour = background: transparent
    }
    x += 6 * k;
  }
  return x;
}

int oTextR(int xr, int y, const char *s, int k, bool lit) { return oText(xr - oTextW(s, k) + 1, y, s, k, lit); }
int oTextC(int xc, int y, const char *s, int k, bool lit) { return oText(xc - oTextW(s, k) / 2, y, s, k, lit); }

void oRect(int x, int y, int w, int h, bool fill, bool lit) {
  if (fill) oled.fillRect(x, y, w, h, lit); else oled.drawRect(x, y, w, h, lit);
}

int oInvLabel(int x, int y, const char *s) {
  oRect(x - 1, y - 1, oTextW(s) + 2, 9, true);
  oText(x, y, s, 1, false);                         // dark text on the box
  return x + oTextW(s) + 2;
}

void oHLine(int x0, int x1, int y, int dash) {
  for (int x = x0; x <= x1; x++) if (!dash || (x / dash) % 2 == 0) oled.drawPixel(x, y, true);
}

void oBar(int x, int y, int w, int h, float frac, bool centre) {
  if (frac < 0) frac = 0; if (frac > 1) frac = 1;
  oRect(x, y, w, h);
  if (centre) {                                     // a centre tick and a marker
    int m = x + w / 2;
    oled.drawPixel(m, y - 1, true); oled.drawPixel(m, y + h, true);
    int p = x + 1 + (int)lroundf(frac * (w - 3));
    oRect(p - 1, y + 1, 3, h - 2, true);
  } else {
    int fw = (int)lroundf(frac * (w - 2));
    if (fw > 0) oRect(x + 1, y + 1, fw, h - 2, true);
  }
}

static const char *const GLYPH[4][7] = {
  { ".....", "..#..", ".###.", "#####", ".....", ".....", "....." },   // ^ up
  { ".....", "#####", ".###.", "..#..", ".....", ".....", "....." },   // ~ down
  { "#....", "##...", "###..", "####.", "###..", "##...", "#...." },   // * play
  { ".....", ".###.", "#####", "#####", "#####", ".###.", "....." } }; // @ beat dot
void oGlyphK(int x, int y, char c, int k, bool lit) {
  int gi = c == '^' ? 0 : c == '~' ? 1 : c == '*' ? 2 : 3;
  for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++)
    if (GLYPH[gi][j][i] == '#') oled.fillRect(x + i * k, y + j * k, k, k, lit);
}
void oGlyph(int x, int y, char c, bool lit) { oGlyphK(x, y, c, 1, lit); }

void oWaveIcon(int x, int y, bool square) {
  static const int8_t SAW[][2] = { {0, 6}, {4, 0}, {4, 6}, {9, 0}, {9, 6} };
  static const int8_t SQR[][2] = { {0, 6}, {0, 0}, {2, 0}, {2, 6}, {5, 6}, {5, 0}, {7, 0}, {7, 6}, {9, 6} };
  const int8_t (*p)[2] = square ? SQR : SAW;
  int n = square ? 9 : 5;
  for (int i = 0; i + 1 < n; i++) oled.drawLine(x + p[i][0], y + p[i][1], x + p[i + 1][0], y + p[i + 1][1], true);
}

void oMidiIcon(int x, int y) {
  static const int8_t P[][2] = { {2,0},{3,0},{4,0},{1,1},{5,1},{0,2},{6,2},{0,3},{6,3},{0,4},{6,4},{1,5},{5,5},{2,6},{3,6},{4,6},{2,3},{4,3},{3,2} };
  for (auto &p : P) oled.drawPixel(x + p[0], y + p[1], true);
}
