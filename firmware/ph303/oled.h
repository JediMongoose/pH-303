// ============================================================================
//  OLED (SSD1306 128 x 64, I2C1): drawing helpers and a non-blocking sender
// ============================================================================
#pragma once
#include <Adafruit_GFX.h>

void oledSetup();
bool oledPresent();
void oledPump();          // core 0 loop: sends the next 32 bytes of a changed frame (~0.8 ms)
void oledShow();          // the canvas is finished: send it if it differs from what's on the glass
bool oledBusy();

extern GFXcanvas1 oled;   // draw here (1 = lit)

// the mock-ups' helpers (make_ph303_oled.py): 5 x 7 font, 6 px per character at size k
int  oText(int x, int y, const char *s, int k = 1, bool lit = true);   // returns the end x
int  oTextW(const char *s, int k = 1);
int  oTextR(int xr, int y, const char *s, int k = 1, bool lit = true);
int  oTextC(int xc, int y, const char *s, int k = 1, bool lit = true);
int  oInvLabel(int x, int y, const char *s);               // text on a lit box
void oRect(int x, int y, int w, int h, bool fill = false, bool lit = true);
void oHLine(int x0, int x1, int y, int dash = 0);
void oBar(int x, int y, int w, int h, float frac, bool centre = false);
void oGlyph(int x, int y, char c, bool lit = true);       // '^' up, '~' down, '*' play, '@' beat dot
void oWaveIcon(int x, int y, bool square);
void oMidiIcon(int x, int y);
