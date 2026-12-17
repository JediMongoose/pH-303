// ============================================================================
//  The panel — runs on core 0
//  4 x 8 key matrix with the 4 encoders in it (scanned at 1 kHz in a timer
//  interrupt), 3 pots with soft pickup, 24 WS2812B LEDs and the OLED.
//
//    white keys 1-8   pick a part; it starts when the playing part's loop ends
//    RUN/STOP         start / stop
//    A/B              the voice the panel controls
//    WAVE             saw / square for that voice
//    ENTER            load the song picked in the song list (queued while playing)
//    encoders         turn: DECAY, ACCENT, MIX A/B, the song list
//                     ALT + turn: TUNING, VOLUME, REVERB, TEMPO
//                     FUNC + turn: DRIVE, DELAY send, FEEDBACK, BARS (the part's length)
//                     push + turn: 8 x faster (any layer)
//    pots             CUT OFF, RESONANCE, ENV MOD (soft pickup)
//    FUNC + ALT held at power-up: the factory songs 1-8 are written again
//
//  Every key, encoder click and pot move is printed on USB serial, so the
//  wiring can be checked one control at a time.
// ============================================================================
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <pico/time.h>
#include <hardware/gpio.h>
#include "shared.h"
#include "oled.h"
#include "qrcodegen.h"
#include "flask_bitmap.h"

static Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

static const char *const KEY_NAME[NUM_KEYS] = {
  "-", "WAVE", "ALT", "A/B", "FUNC", "ENTER", "RUN/STOP",
  "KEY 1", "KEY 2", "KEY 3", "KEY 4", "KEY 5", "KEY 6", "KEY 7", "KEY 8",
  "DECAY push", "ACCENT push", "MIX push", "SONG push",
};
static const char *const ENC_NAME[NUM_ENC] = { "DECAY", "ACCENT", "MIX A/B", "SONG" };
static const uint8_t PUSH_KEY[NUM_ENC] = { K_DECAY_PUSH, K_ACCENT_PUSH, K_MIX_PUSH, K_SONG_PUSH };

// ============================================================ matrix (timer interrupt)
static volatile bool    keyDown[NUM_KEYS];
static uint8_t          keyInteg[NUM_KEYS];         // debounce integrators
static volatile uint8_t keyQ[64];                   // key events: key | 0x80 = down
static volatile uint8_t keyQHead = 0, keyQTail = 0;
static volatile int16_t encCount[NUM_ENC];
static uint8_t          encState[NUM_ENC];
static repeating_timer_t scanTimer;

static void scanMatrix() {
  bool raw[NUM_KEYS] = {};
  uint8_t rows[4];
  for (int c = 0; c < 4; c++) {
    gpio_set_dir(COL_PINS[c], GPIO_OUT);           // drive the column low (its output level is 0)
    busy_wait_us_32(8);                            // let the rows settle
    uint32_t in = gpio_get_all();
    gpio_set_dir(COL_PINS[c], GPIO_IN);            // back to high-impedance
    uint8_t r = 0;
    for (int i = 0; i < 8; i++) if (!(in & (1u << ROW_PINS[i]))) r |= 1 << i;
    rows[c] = r;
    for (int i = 0; i < 8; i++) {
      uint8_t k = KEYMAP[c][i];
      if (k != K_NONE && k != K_ENC && (r & (1 << i))) raw[k] = true;
    }
  }
  // encoders: quadrature from the CLK and DT contacts
  static const int8_t QDEC[16] = { 0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0 };
  for (int e = 0; e < NUM_ENC; e++) {
    uint8_t r = rows[ENC_COL[e]];
    uint8_t s = ((r >> ENC_ROW[e]) & 1 ? 0 : 2) | ((r >> (ENC_ROW[e] + 1)) & 1 ? 0 : 1);   // 1 = open
    encCount[e] = encCount[e] + QDEC[(encState[e] << 2) | s];
    encState[e] = s;
  }
  for (int k = 1; k < NUM_KEYS; k++) {
    if (raw[k]) { if (keyInteg[k] < 5) keyInteg[k]++; } else if (keyInteg[k] > 0) keyInteg[k]--;
    bool nd = keyDown[k] ? keyInteg[k] > 0 : keyInteg[k] >= 5;
    if (nd == keyDown[k]) continue;
    keyDown[k] = nd;
    uint8_t h = keyQHead, n = (h + 1) & 63;
    if (n != keyQTail) { keyQ[h] = k | (nd ? 0x80 : 0); keyQHead = n; }
  }
}
static bool scanCb(repeating_timer_t *) { scanMatrix(); return true; }

// ============================================================ state
static const uint8_t POT_PARAM[3] = { P_CUTOFF, P_RESO, P_ENVMOD };
static float potRaw[3], potVal[3], potPrev[3];
static bool  picked[3];
static bool  ignoreKey[NUM_KEYS];                   // held at power-up: ignored until released

static uint32_t infoUntil = 0;                      // the info pages (FUNC + ENTER): Wi-Fi, system, about
static int8_t   infoPage = 0;
#define INFO_PAGES 3
#define INFO_MS    30000
static int8_t   showP = -1;                         // value on show (a Param, or SHOW_BARS)
#define SHOW_BARS 100
static bool     showFast = false;
static uint32_t showUntil = 0;
static int8_t   pickPot = -1;                       // pot waiting for its value (pickup screen)
static uint32_t pickUntil = 0;
static bool     listOpen = false;                   // the song list
static int      listPos = 0;
static uint32_t listUntil = 0;
static char     msg[2][22];
static uint32_t msgUntil = 0;
static uint32_t barsUntil = 0;                      // the strip shows the part's length
static uint32_t lastSwap = 0;

static void message(const char *a, const char *b = "") {
  strncpy(msg[0], a, 21); strncpy(msg[1], b, 21);
  msgUntil = millis() + 2000;
}

void uiParamChangedExternally(int p) {             // MIDI CC moved a value
  for (int i = 0; i < 3; i++) if (POT_PARAM[i] == p) picked[i] = false;
}

static void rearmPots() {
  for (int i = 0; i < 3; i++)
    picked[i] = fabsf(potVal[i] - param(g.editVoice, POT_PARAM[i])) < 0.02f;
}

static void show(int p, bool fast = false) {
  showP = p; showFast = fast; showUntil = millis() + 2000;
  listOpen = false; pickPot = -1; infoUntil = 0;
}

static int  songNum() { return bufSong[g.curBuf]; }
static char voiceChar() { return 'A' + g.editVoice; }

// ============================================================ value names and text
static const char *paramName(int p) {
  switch (p) {
    case P_CUTOFF: return "CUT OFF";   case P_RESO:   return "RESONANCE"; case P_ENVMOD: return "ENV MOD";
    case P_DECAY:  return "DECAY";     case P_ACCENT: return "ACCENT";    case P_WAVE:   return "WAVE";
    case P_TUNING: return "TUNING";    case P_DRIVE:  return "DRIVE";     case P_DSEND:  return "DELAY SEND";
    case P_SUB:    return "SUB";       case P_TEMPO:  return "TEMPO";     case P_VOLUME: return "VOLUME";
    case P_MIX:    return "MIX A/B";   case P_DTIME:  return "DELAY TIME"; case P_DFB:   return "FEEDBACK";
    case P_REVERB: return "REVERB";    case SHOW_BARS: return "BARS";
  }
  return "?";
}

static int to127(float x) { return (int)lroundf(x * 127.0f); }

static void valueText(char *b, int p) {
  float x = p < NUM_PARAMS ? (float)param(g.editVoice, p) : 0;
  switch (p) {
    case P_TUNING: snprintf(b, 8, "%+d", (int)lroundf((x - 0.5f) * 200.0f)); break;   // cents
    case P_MIX:
      if (x < 0.01f) strcpy(b, "A"); else if (x > 0.99f) strcpy(b, "B");
      else if (fabsf(x - 0.5f) < 0.005f) strcpy(b, "A+B"); else snprintf(b, 8, "%d", to127(x));
      break;
    case P_TEMPO:  snprintf(b, 8, "%d", (int)lroundf(paramToBpm(x))); break;
    case P_WAVE:   strcpy(b, x < 0.5f ? "SAW" : "SQUARE"); break;
    case P_DTIME:  strcpy(b, DELAY_NAMES[delayDivision(x)]); break;
    case SHOW_BARS: snprintf(b, 8, "%d", curSong().bars[g.curPart]); break;
    default:       snprintf(b, 8, "%d", to127(x)); break;
  }
}

// ============================================================ actions
static void nudge(int p, float d, bool fast) {
  volatile float &x = param(g.editVoice, p);
  float old = x, nx = constrain(old + d, 0.0f, 1.0f);
  bool mid = p == P_TUNING || p == P_MIX;             // in tune / both voices: stop there on the way past
  if (mid && (old - 0.5f) * (nx - 0.5f) < 0) nx = 0.5f;
  x = nx;
  show(p, fast);
  char v[8]; valueText(v, p);
  Serial.printf("%s%s %s\n", p < NUM_VPARAMS ? (g.editVoice ? "B " : "A ") : "", paramName(p), v);
}

static void selectPart(int part) {
  SongData &s = curSong();
  if (s.bars[part] == 0) { Serial.printf("part %d is empty\n", part + 1); return; }
  if (g.playing) {
    g.pendingPart = (part == g.curPart) ? -1 : part;
    Serial.printf("part %d%s\n", part + 1, g.pendingPart >= 0 ? " (when this part's loop ends)" : "");
  } else {
    g.curPart = part; g.pendingPart = -1;
    Serial.printf("part %d\n", part + 1);
  }
}

static int firstPart(const SongData &s) {
  for (int p = 0; p < NUM_PARTS; p++) if (s.bars[p]) return p;
  return 0;
}

// load song num: queued while playing (starts when the playing part's loop ends)
static void loadSong(int num) {
  if (num < 0) return;
  if (num == songNum()) {                            // the one playing: cancel a queued song
    if (g.queuedBuf >= 0) { g.queuedBuf = -1; Serial.println("queued song cancelled"); }
    return;
  }
  if (g.queuedBuf >= 0 && bufSong[g.queuedBuf] == num) return;
  int b = storageFreeBuf();
  if (b < 0) { message("STOP TO SAVE", "EDITED SONGS"); Serial.println("no room: stop, so the edited songs are saved"); return; }
  if (!storageLoadSong(num, g.songs[b])) { message("LOAD FAILED"); return; }
  bufSong[b] = num; bufDirty[b] = false;
  if (g.playing) {
    g.queuedBuf = b;
    Serial.printf("song %d %s queued\n", num + 1, g.songs[b].name);
  } else {
    SongData &old = curSong();
    if (soundDiffers(old)) storageMarkDirty(g.curBuf);
    soundToSong(old);
    g.queuedBuf = -1;
    g.curBuf = b;
    songToSound(curSong());
    g.curPart = firstPart(curSong());
    g.pendingPart = -1;
    rearmPots();
    Serial.printf("song %d %s\n", num + 1, curSong().name);
  }
}

// ---- for the web page (web.cpp, core 0)
void uiSelectPart(int part) { if (part >= 0 && part < NUM_PARTS) selectPart(part); }
void uiLoadSong(int num) { loadSong(num); }
void uiSetVoice(int v) { if (v != g.editVoice) { g.editVoice = v & 1; rearmPots(); } }
void uiMessage(const char *a, const char *b) { message(a, b); }
void uiReloadCurrent() {
  int num = bufSong[g.curBuf];
  if (!storageExists(num)) num = storageSongAt(0);
  if (num < 0 || !storageLoadSong(num, curSong())) { songClear(curSong(), "EMPTY"); num = -1; }
  bufSong[g.curBuf] = num; bufDirty[g.curBuf] = false;
  g.queuedBuf = -1;
  songToSound(curSong());
  g.curPart = firstPart(curSong());
  g.pendingPart = -1;
  rearmPots();
}

static void keyPressed(int k) {
  if (k == K_ENTER && keyDown[K_FUNC]) {             // FUNC + ENTER: the info pages (again: close them)
    infoUntil = infoUntil ? 0 : millis() + INFO_MS;
    infoPage = 0;
    listOpen = false;
    return;
  }
  if (k == K_ENTER && infoUntil) {                   // ENTER: the next page
    infoPage = (infoPage + 1) % INFO_PAGES;
    infoUntil = millis() + INFO_MS;
    return;
  }
  if (k != K_FUNC) infoUntil = 0;                    // any other key closes it (and still does its job)
  if (k >= K_PART1 && k <= K_PART8) { selectPart(k - K_PART1); return; }
  switch (k) {
    case K_RUN:
      events.push(EV_PLAY_TOGGLE);
      Serial.println(g.playing ? "stop" : "play");
      break;
    case K_AB:
      g.editVoice ^= 1;
      rearmPots();
      Serial.printf("voice %c\n", voiceChar());
      break;
    case K_WAVE: {
      volatile float &w = param(g.editVoice, P_WAVE);
      w = w < 0.5f ? 1.0f : 0.0f;
      Serial.printf("%c wave %s\n", voiceChar(), w < 0.5f ? "saw" : "square");
      break;
    }
    case K_ENTER:
      if (listOpen) { loadSong(storageSongAt(listPos)); listOpen = false; }
      break;
  }
}

static void processKeys() {
  while (keyQTail != keyQHead) {
    uint8_t e = keyQ[keyQTail];
    keyQTail = (keyQTail + 1) & 63;
    int k = e & 0x7F;
    bool down = e & 0x80;
    Serial.printf("%s %s\n", KEY_NAME[k], down ? "down" : "up");
    if (!down) { ignoreKey[k] = false; continue; }
    if (ignoreKey[k]) continue;
    keyPressed(k);
  }
}

static void processEncoders() {
  static int16_t rest[NUM_ENC];
  for (int e = 0; e < NUM_ENC; e++) {
    noInterrupts();
    int16_t c = encCount[e];
    encCount[e] = 0;
    interrupts();
    rest[e] += c * ENC_DIR[e];
    int clicks = rest[e] / ENC_STEPS_PER_DETENT;
    if (!clicks) continue;
    rest[e] -= clicks * ENC_STEPS_PER_DETENT;
    bool fast = keyDown[PUSH_KEY[e]];
    int  n = clicks * (fast ? FAST_STEPS : 1);
    bool fn = keyDown[K_FUNC], alt = keyDown[K_ALT] && !fn;
    Serial.printf("%s%s%s %+d\n", fn ? "FUNC + " : alt ? "ALT + " : "", ENC_NAME[e], fast ? " (pushed: fast)" : "", clicks);
    if (infoUntil && e == ENC_SONG && !fn && !alt) {  // the info pages: SONG turns the page
      infoPage = (infoPage + (clicks > 0 ? 1 : INFO_PAGES - 1)) % INFO_PAGES;
      infoUntil = millis() + INFO_MS;
      continue;
    }
    float d = n / 127.0f;
    switch (e) {
      case ENC_DECAY:
        if (fn) nudge(P_DRIVE, d, fast);
        else if (alt) nudge(P_TUNING, n * 0.005f, fast);   // 1 cent per click
        else nudge(P_DECAY, d, fast);
        break;
      case ENC_ACCENT:
        if (fn) nudge(P_DSEND, d, fast);
        else if (alt) nudge(P_VOLUME, d, fast);
        else nudge(P_ACCENT, d, fast);
        break;
      case ENC_MIX:
        if (fn) nudge(P_DFB, d, fast);
        else if (alt) nudge(P_REVERB, d, fast);
        else nudge(P_MIX, d, fast);
        break;
      case ENC_SONG:
        if (fn) {                                    // BARS: the part's length
          SongData &s = curSong();
          int p = g.curPart, old = s.bars[p];
          int nb = constrain((old ? old : 0) + clicks, 1, MAX_BARS);
          for (int b = old; b < nb; b++) {           // new bars repeat the loop (if they are empty)
            bool empty = true;
            for (int v = 0; v < NUM_VOICES; v++) for (int i = 0; i < NUM_STEPS; i++)
              if ((s.steps[p][b][v][i].flags & ST_KIND) != ST_REST) empty = false;
            if (empty && old > 0) memcpy(s.steps[p][b], s.steps[p][b % old], sizeof(s.steps[p][b]));
          }
          s.bars[p] = nb;
          storageMarkDirty(g.curBuf);
          show(SHOW_BARS, fast);
          barsUntil = millis() + 2000;
          Serial.printf("part %d: %d bars\n", p + 1, nb);
        } else if (alt) {                            // tempo, 1 BPM per click
          param(0, P_TEMPO) = bpmToParam(roundf(paramToBpm(param(0, P_TEMPO))) + n);
          show(P_TEMPO, fast);
          Serial.printf("tempo %.0f BPM\n", paramToBpm(param(0, P_TEMPO)));
        } else {                                     // the song list
          int cnt = storageSongCount();
          if (!cnt) break;
          if (!listOpen) {
            int at = storageIndexOf(g.queuedBuf >= 0 ? bufSong[g.queuedBuf] : songNum());
            listPos = at < 0 ? 0 : at;
            listOpen = true;
          }
          listPos = constrain(listPos + n, 0, cnt - 1);
          listUntil = millis() + 8000;
          showUntil = 0; pickPot = -1;
          int num = storageSongAt(listPos);
          Serial.printf("song list: %d %s (ENTER loads it)\n", num + 1, storageSongName(num));
        }
        break;
    }
  }
}

// ============================================================ pots
static void readPots() {
  for (int p = 0; p < 3; p++) {
    float r = analogRead(POT_PINS[p]) / 4095.0f;
    if (POT_INVERT[p]) r = 1.0f - r;
    potRaw[p] += 0.2f * (potLinear(r) - potRaw[p]);
  }
}

static void processPots() {
  for (int p = 0; p < 3; p++) {
    float v = potRaw[p];
    if (fabsf(v - potVal[p]) < 0.012f) continue;            // hysteresis (ADC noise)
    potPrev[p] = potVal[p];
    potVal[p] = v;
    float vc = constrain((v - 0.01f) / 0.98f, 0.0f, 1.0f);  // reach both ends
    volatile float &x = param(g.editVoice, POT_PARAM[p]);
    // soft pickup: take over once the pot reaches or crosses the stored value
    if (!picked[p] && (fabsf(vc - x) < 0.02f || (potPrev[p] - x) * (v - x) <= 0.0f)) picked[p] = true;
    if (picked[p]) {
      x = vc;
      show(POT_PARAM[p]);
    } else {
      pickPot = p; pickUntil = millis() + 2000;
      showUntil = 0; listOpen = false;
    }
  }
}

// ============================================================ LEDs
static uint32_t col(float r, float gg, float b, float lvl) {
  lvl *= LED_LEVEL * 255.0f;
  return Adafruit_NeoPixel::Color((uint8_t)(r * lvl), (uint8_t)(gg * lvl), (uint8_t)(b * lvl));
}
static uint32_t voiceCol(int v, float lvl) { return v ? col(1, 0, 1, lvl) : col(0, 1, 0, lvl); }

static void drawLeds() {
  uint32_t now = millis();
  const SongData &s = curSong();
  int v = g.editVoice;
  strip.clear();
  if (now < barsUntil) {                            // BARS: 2 LEDs per bar
    int n = 2 * s.bars[g.curPart];
    for (int i = 0; i < n && i < 16; i++) strip.setPixelColor(LED_STEP0 + i, col(1, 0.45f, 0, 0.5f));
  } else {                                          // the 16 steps of the bar playing
    int part = g.curPart < NUM_PARTS ? g.curPart : 0;
    int bar = g.playing && g.playBar >= 0 ? g.playBar : 0;
    if (bar >= MAX_BARS) bar = 0;
    const Step *st = s.steps[part][bar][v];
    for (int i = 0; i < NUM_STEPS; i++) {
      uint8_t f = st[i].flags, kind = f & ST_KIND;
      uint32_t c = 0;
      if (kind == ST_NOTE) c = voiceCol(v, (f & SF_ACCENT) ? 1.0f : 0.15f);
      else if (kind == ST_TIE) c = voiceCol(v, 0.05f);
      if (kind == ST_NOTE && i > 0 && (st[i - 1].flags & SF_SLIDE) && (st[i - 1].flags & ST_KIND) == ST_NOTE)
        c = voiceCol(v, (f & SF_ACCENT) ? 1.0f : 0.15f) | col(0.25f, 0.25f, 0.25f, 0.15f);   // slid into: a soft glow
      if (g.playing && g.playStep == i) c = col(1, 1, 1, 0.6f);
      strip.setPixelColor(LED_STEP0 + i, c);
    }
  }
  bool blink = (now / 150) & 1;
  for (int p = 0; p < NUM_PARTS; p++) {             // PART: playing bright, queued blinks, with notes dim
    uint32_t c = 0;
    if (p == g.curPart && s.bars[p]) c = col(1, 0.55f, 0.15f, 1.0f);
    else if (p == g.pendingPart) c = blink ? col(1, 0.55f, 0.15f, 1.0f) : 0;
    else if (s.bars[p]) c = col(1, 0.55f, 0.15f, 0.08f);
    strip.setPixelColor(partLed(p), c);
  }
  strip.show();
}

static void bootSwoosh() {
  for (int i = 0; i < 16 + NUM_PARTS; i++) {
    strip.clear();
    int led = i < 16 ? LED_STEP0 + i : partLed(i - 16);
    strip.setPixelColor(led, i < 16 ? voiceCol(0, 0.6f) : voiceCol(1, 0.6f));
    strip.show();
    delay(25);
  }
  strip.clear(); strip.show();
}

// ============================================================ OLED screens
static void statusLine() {
  if (g.playing) oGlyph(0, 1, '*');
  else oRect(0, 2, 5, 5, true);
  char vc[2] = { voiceChar(), 0 };
  oInvLabel(10, 1, vc);
  oWaveIcon(22, 1, param(g.editVoice, P_WAVE) >= 0.5f);
  if (g.extClock || midiActivity()) oMidiIcon(38, 1);
  char bpm[8];
  snprintf(bpm, sizeof bpm, "%d", (int)lroundf(g.extClock ? g.extBpm : paramToBpm(param(0, P_TEMPO))));
  oTextR(127, 1, bpm);
  if (g.playing && (g.tickCount % 24) < 8) oGlyph(127 - oTextW(bpm) - 8, 1, '@');
  oHLine(0, 127, 10, 2);
}

static void screenHome() {
  const SongData &s = curSong();
  statusLine();
  char b[24];
  snprintf(b, sizeof b, "%02d", songNum() + 1);
  oText(0, 14, b);
  int k = strlen(s.name) <= 10 ? 2 : 1;
  oTextC(64, k == 2 ? 25 : 29, s.name, k);
  snprintf(b, sizeof b, "P%d", g.curPart + 1);
  oText(0, 54, b);
  int bars = s.bars[g.curPart];
  int on = g.playing && g.playBar >= 0 ? g.playBar + 1 : 0;
  for (int i = 0; i < bars; i++) oRect(16 + i * 9, 54, 7, 7, i < on);
  bool blink = (millis() / 300) & 1;
  if (g.queuedBuf >= 0) {                             // a queued song
    snprintf(b, sizeof b, "%02d", bufSong[g.queuedBuf] + 1);
    int w = oTextW(b);
    oText(127 - w - 10, 54, ">");
    if (blink) oInvLabel(127 - w, 54, b); else oText(127 - w, 54, b);
  } else if (g.pendingPart >= 0) {                    // a queued part
    snprintf(b, sizeof b, "P%d", g.pendingPart + 1);
    int w = oTextW(b);
    oText(127 - w - 10, 54, ">");
    if (blink) oInvLabel(127 - w, 54, b); else oText(127 - w, 54, b);
  }
}

static void screenKnob() {
  statusLine();
  char v[12];
  valueText(v, showP);
  if (showP == P_TEMPO) {                             // the tempo, large, and the beat in the bar
    oTextC(64, 15, v, 4);
    int beat = g.playing ? (g.tickCount / 24) % 4 : -1;
    for (int i = 0; i < 4; i++) oRect(34 + i * 16, 54, 10, 7, i == beat);
    return;
  }
  oTextC(64, 14, paramName(showP));
  if (showFast) oInvLabel(127 - oTextW("FAST"), 14, "FAST");
  oTextC(64, 25, v, strlen(v) <= 4 ? 3 : 2);
  float x = showP == SHOW_BARS ? curSong().bars[g.curPart] / (float)MAX_BARS : (float)param(g.editVoice, showP);
  oBar(0, 54, 128, 9, x, showP == P_TUNING || showP == P_MIX);
}

static void screenLayer(bool fn) {
  oRect(0, 0, 128, 10, true);
  oTextC(64, 1, fn ? "FUNC" : "ALT", 1, false);
  static const uint8_t FP[4] = { P_DRIVE, P_DSEND, P_DFB, SHOW_BARS };
  static const uint8_t AP[4] = { P_TUNING, P_VOLUME, P_REVERB, P_TEMPO };
  static const char *const FN[4] = { "DRIVE", "DELAY", "FEEDBACK", "BARS" };
  static const char *const AN[4] = { "TUNING", "VOLUME", "REVERB", "TEMPO" };
  for (int i = 0; i < 4; i++) {
    char v[12];
    valueText(v, fn ? FP[i] : AP[i]);
    int y = 14 + i * 12;
    oText(4, y, fn ? FN[i] : AN[i]);
    oTextR(123, y, v);
  }
}

static void screenSongs() {
  int cnt = storageSongCount();
  oRect(0, 0, 128, 10, true);
  oText(2, 1, "SONGS", 1, false);
  char b[24];
  snprintf(b, sizeof b, "%d/%d", listPos + 1, cnt);
  oTextR(125, 1, b, 1, false);
  for (int d = -1; d <= 1; d++) {
    int i = listPos + d;
    if (i < 0 || i >= cnt) continue;
    int num = storageSongAt(i);
    snprintf(b, sizeof b, "%02d %s", num + 1, storageSongName(num));
    int y = 27 + d * 13;
    if (d == 0) { oRect(0, 25, 128, 11); oText(2, y, b); }
    else oText(0, y, b);
    if (num == songNum()) oTextR(d == 0 ? 125 : 127, y, "*");
  }
  int num = storageSongAt(listPos);
  oText(0, 55, num == songNum() ? "PLAYING" :
               (g.queuedBuf >= 0 && bufSong[g.queuedBuf] == num) ? "QUEUED" : "ENTER: LOAD");
}

static void screenPickup() {
  statusLine();
  int p = POT_PARAM[pickPot];
  float stored = param(g.editVoice, p);
  float knob = constrain((potVal[pickPot] - 0.01f) / 0.98f, 0.0f, 1.0f);
  oTextC(64, 14, paramName(p));
  char b[12];
  snprintf(b, sizeof b, "%c %d", knob < stored ? '^' : '~', to127(stored));
  oTextC(64, 25, b, 3);
  int y = 53;
  oRect(0, y, 128, 9);
  int xs = 1 + (int)lroundf(stored * 125), xk = 1 + (int)lroundf(knob * 125);
  oRect(xk - 1, y + 1, 3, 7, true);                   // the knob now
  oRect(xs - 2, y - 2, 5, 13);                         // the value it must reach
  if (xs > xk) oHLine(xk + 3, xs - 4, y + 4, 2); else oHLine(xs + 3, xk - 3, y + 4, 2);
}

static void screenMessage() {
  statusLine();
  oTextAs(64 - oTextW(msg[0]) / 2, 24, msg[0]);     // as written: network names and passwords
  oTextAs(64 - oTextW(msg[1]) / 2, 36, msg[1]);
}

// ---------------------------------------------------------------- Wi-Fi screen
// a QR code on the left (its own network: a phone camera joins it; on a
// network: it opens the page), the details on the right
static uint8_t qr[qrcodegen_BUFFER_LEN_FOR_VERSION(5)];
static bool    qrOk = false;
static char    qrText[96] = "";

static void qrEscape(char *&o, const char *s, const char *end) {   // WIFI: strings escape \ ; , : "
  for (; *s && o < end - 2; s++) {
    if (strchr("\\;,:\"", *s)) *o++ = '\\';
    *o++ = *s;
  }
}

static void qrMake(const char *text) {
  if (!strcmp(text, qrText)) return;                  // unchanged: keep the one made
  strncpy(qrText, text, sizeof qrText - 1);
  static uint8_t tmp[sizeof qr];
  qrOk = qrcodegen_encodeText(text, tmp, qr, qrcodegen_Ecc_LOW, 1, 5, qrcodegen_Mask_AUTO, true);
}

static int qrDraw() {                                 // returns the width used
  if (!qrOk) return 0;
  int n = qrcodegen_getSize(qr);
  int k = n + 2 <= 32 ? 2 : 1;                        // 2 px a module up to version 3
  int q = constrain((64 / k - n) / 2, 1, 2);          // the quiet border (lit): 2 leaves room for 11 characters
  int w = (n + 2 * q) * k, y0 = (64 - w) / 2;
  oRect(0, y0, w, w, true);
  for (int y = 0; y < n; y++)
    for (int x = 0; x < n; x++)
      if (qrcodegen_getModule(qr, x, y)) oled.fillRect((q + x) * k, y0 + (q + y) * k, k, k, 0);
  return w;
}

static void pageDots(bool onBar) {                    // top right: which info page
  for (int i = 0; i < INFO_PAGES; i++)
    oRect(116 + i * 4, 3, 3, 3, i == infoPage, !onBar);
}

static void screenSystem() {
  static uint32_t at = 0, heapFree, heapTotal, fsUsed, fsTotal;
  static float temp;
  static bool fsOk;
  uint32_t now = millis();
  if (!at || now - at >= 500) {                       // twice a second is plenty (the file system is walked)
    at = now | 1;
    heapFree = rp2040.getFreeHeap(); heapTotal = rp2040.getTotalHeap();
    fsOk = storageFsUsage(fsUsed, fsTotal);
    temp = analogReadTemp();
  }
  oRect(0, 0, 128, 10, true);
  oText(2, 1, "SYSTEM", 1, false);
  pageDots(true);
  const int budget = AUDIO_BLOCK * 1000000L / SAMPLE_RATE;
  char b[24];
  oText(0, 13, "AUDIO CPU");
  snprintf(b, sizeof b, "%lu%% MAX %lu%%", (unsigned long)(g.cpuAvgUs * 100 / budget), (unsigned long)(g.cpuMaxUs * 100 / budget));
  oTextR(127, 13, b);
  oText(0, 23, "DROPOUTS");
  snprintf(b, sizeof b, "%lu", (unsigned long)g.underruns);
  oTextR(127, 23, b);
  oText(0, 33, "RAM FREE");
  snprintf(b, sizeof b, "%luK/%luK", (unsigned long)(heapFree / 1024), (unsigned long)(heapTotal / 1024));
  oTextR(127, 33, b);
  oText(0, 43, "FLASH");
  if (fsOk) snprintf(b, sizeof b, "%luK/%luK", (unsigned long)(fsUsed / 1024), (unsigned long)(fsTotal / 1024));
  else strcpy(b, "NO FILES");
  oTextR(127, 43, b);
  uint32_t up = now / 1000;
  snprintf(b, sizeof b, "UP %lu:%02lu:%02lu", (unsigned long)(up / 3600), (unsigned long)(up / 60 % 60), (unsigned long)(up % 60));
  oText(0, 55, b);
  snprintf(b, sizeof b, "%dC", (int)lroundf(temp));
  oTextR(127, 55, b);
}

static void screenAbout() {
  qrMake("HTTPS://GITHUB.COM/JEDIMONGOOSE/PH-303");  // capitals: the QR code's compact mode (GitHub ignores case)
  int x = qrDraw() + 4;
  pageDots(false);
  oTextAs(x, 1, "pH-303");
  oText(x, 13, "TWO-VOICE");
  oText(x, 23, "303 SYNTH");
  oInvLabel(x, 36, "SCAN FOR");
  oText(x, 46, "CODE, DOCS");
  oText(x, 56, "& UPDATES");
}

static void screenWifi() {
  WebInfo w;
  webInfo(w);
  char b[96], t[12];
  if (w.mode == 1 || w.mode == 3) {
    if (w.mode == 1) {
      char *o = b, *end = b + sizeof b;
      o += snprintf(o, end - o, "WIFI:T:WPA;S:");
      qrEscape(o, w.ssid, end - 6);
      o += snprintf(o, end - o, ";P:");
      qrEscape(o, w.pass, end - 3);
      snprintf(o, end - o, ";;");
    } else snprintf(b, sizeof b, "http://%s/", w.ip);
    qrMake(b);
    int x = qrDraw() + 4;
    pageDots(false);
    snprintf(t, sizeof t, "%.11s", w.ssid);
    if (w.mode == 1) {
      oInvLabel(x, 1, "NETWORK");  oTextAs(x, 11, t);
      snprintf(t, sizeof t, "%.11s", w.pass);
      oInvLabel(x, 23, "PASSWORD"); oTextAs(x, 33, t);
    } else {
      oInvLabel(x, 1, "WI-FI");    oTextAs(x, 11, t);
      oInvLabel(x, 23, "WEB PAGE");
      snprintf(t, sizeof t, "%.11s", w.host);
      oTextAs(x, 33, t);
    }
    if (strlen(w.ip) <= 11) oText(x, 50, w.ip);
    else {                                            // 192.168.100.200: over two lines, after the second dot
      const char *d = strchr(strchr(w.ip, '.') + 1, '.') + 1;
      snprintf(t, sizeof t, "%.*s", (int)(d - w.ip), w.ip);
      oText(x, 45, t);
      oText(x, 55, d);
    }
    return;
  }
  oRect(0, 0, 128, 10, true);
  oTextC(64, 1, "WI-FI", 1, false);
  pageDots(true);
  if (w.mode == 2) {
    oTextC(64, 18, "JOINING");
    snprintf(b, sizeof b, "%.21s", w.ssid);
    oTextAs(64 - oTextW(b) / 2, 30, b);
    oTextC(64, 46, "ONE MOMENT");
  } else {
    oTextC(64, 24, "OFF");
    oTextC(64, 36, "(WEB_ENABLED 0)");
  }
}

static void drawScreen() {
  uint32_t now = millis();
  oled.fillScreen(0);
  if (infoUntil && (int32_t)(now - infoUntil) < 0) {
    if (infoPage == 1) screenSystem(); else if (infoPage == 2) screenAbout(); else screenWifi();
  }
  else if (now < msgUntil) screenMessage();
  else if (listOpen && now < listUntil) screenSongs();
  else if (pickPot >= 0 && now < pickUntil) screenPickup();
  else if (showP >= 0 && now < showUntil) screenKnob();
  else if (keyDown[K_FUNC] || keyDown[K_ALT]) screenLayer(keyDown[K_FUNC]);
  else screenHome();
  if (listOpen && now >= listUntil) listOpen = false;
  if (infoUntil && (int32_t)(now - infoUntil) >= 0) infoUntil = 0;
  oledShow();
}

// ---------------------------------------------------------------- start-up
// The glass stays dark until this runs (its RAM is random at power-up).
// Snow fades in, the logo (the case's flask and pH-303) tunes in out of it
// like an old TV, the flask fills up from the bottom, then it all dissolves
// into the home screen. The LED swoosh runs along with the tuning. ~2.3 s.
static uint32_t rngState = 1;
static inline uint32_t rnd() { rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5; return rngState; }
static inline uint8_t pixHash(int x, int y) {        // a fixed random order for the dissolve
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return (h ^ (h >> 16)) & 0xFF;
}
static inline bool getPx(const uint8_t *b, int x, int y) {
  return x >= 0 && x < 128 && (b[y * 16 + (x >> 3)] & (0x80 >> (x & 7)));
}

static void bootIntro() {
  if (!oledPresent()) { bootSwoosh(); return; }
  static uint8_t logo[1024], home[1024];
  const int FX = 2, FY = (64 - FLASK_H) / 2;          // the flask on the left, pH-303 beside it (as drawn)
  oled.fillScreen(0);                                 // the logo: the flask empty
  oled.drawBitmap(FX, FY, FLASK_OUTLINE, FLASK_W, FLASK_H, 1);
  oled.setTextColor(1);
  oled.setTextSize(2);
  oled.setCursor(FX + FLASK_W + 6, 38);
  oled.print("pH-303");
  oled.setTextSize(1);
  memcpy(logo, oled.getBuffer(), sizeof logo);
  oled.fillScreen(0);
  screenHome();
  memcpy(home, oled.getBuffer(), sizeof home);

  const uint32_t SNOW = 350, TUNE = 1150, HOLD = 1850, END = 2350;
  rngState = time_us_32() | 1;
  uint8_t *buf = oled.getBuffer();
  uint32_t t0 = millis();
  bool on = false;
  int ledsShown = -1;
  for (;;) {
    uint32_t t = millis() - t0;
    if (t > END) break;
    if (t < SNOW) {                                   // snow
      for (int i = 0; i < 1024; i++) buf[i] = rnd();
    } else if (t < TUNE) {                            // the logo tunes in
      float u = (t - SNOW) / (float)(TUNE - SNOW);
      uint8_t keep = (uint8_t)(u * u * 255), noise = (uint8_t)((1 - u) * 128);
      int amp = (int)((1 - u) * (1 - u) * 48);
      int shift = 0;
      for (int y = 0; y < 64; y++) {
        if ((y & 3) == 0) shift = amp ? (int)(rnd() % (2 * amp + 1)) - amp : 0;   // torn bands
        for (int bx = 0; bx < 16; bx++) {
          uint8_t v = 0;
          for (int bit = 0; bit < 8; bit++) {
            int x = bx * 8 + bit;
            uint32_t r = rnd();
            bool px = (r & 0xFF) < keep ? getPx(logo, x + shift, y) : ((r >> 8) & 0xFF) < noise;
            if (px) v |= 0x80 >> bit;
          }
          buf[y * 16 + bx] = v;
        }
      }
    } else {
      memcpy(buf, logo, 1024);
      float u = constrain((t - TUNE) / 500.0f, 0.0f, 1.0f);   // the flask fills from the bottom
      int top = FLASK_H - (int)(u * u * (2 - u) * FLASK_H);   // eases in, slows at the top
      const int bw = (FLASK_W + 7) / 8;
      for (int y = top; y < FLASK_H; y++)
        for (int x = 0; x < FLASK_W; x++)
          if (FLASK_LIQUID[y * bw + (x >> 3)] & (0x80 >> (x & 7))) oled.drawPixel(FX + x, FY + y, 1);
      if (t >= HOLD) {                                // dissolve into the home screen, sparkling at the edge
        memcpy(logo, buf, 1024);                      // (logo now holds the full flask)
        int v = (int)((t - HOLD) / (float)(END - HOLD) * 284);
        for (int y = 0; y < 64; y++)
          for (int x = 0; x < 128; x++) {
            int d = v - pixHash(x, y);
            bool px = d < 0 ? getPx(logo, x, y) : d < 28 ? true : getPx(home, x, y);
            uint8_t &by = buf[y * 16 + (x >> 3)], m = 0x80 >> (x & 7);
            by = px ? (by | m) : (by & ~m);
          }
      }
    }
    oledShowNow();
    if (!on) { oledContrast(0); oledPower(true); on = true; }
    if (t < SNOW) oledContrast((uint8_t)(t * 0xCF / SNOW));
    else oledContrast(0xCF);
    int led = t < SNOW ? -1 : (int)((t - SNOW) * (16 + NUM_PARTS) / (TUNE - SNOW));   // the LED swoosh
    if (led != ledsShown) {
      ledsShown = led;
      strip.clear();
      if (led >= 0 && led < 16 + NUM_PARTS)
        strip.setPixelColor(led < 16 ? LED_STEP0 + led : partLed(led - 16), led < 16 ? voiceCol(0, 0.6f) : voiceCol(1, 0.6f));
      strip.show();
    }
  }
  memcpy(buf, home, 1024);
  oledShowNow();
  strip.clear(); strip.show();
}

// ============================================================ setup / loop
void uiSetup() {
  for (int c = 0; c < 4; c++) { gpio_init(COL_PINS[c]); gpio_disable_pulls(COL_PINS[c]); gpio_put(COL_PINS[c], 0); gpio_set_dir(COL_PINS[c], GPIO_IN); }   // no pull-down: it would hold a pressed key's row half-low (ghost keys in the other columns)
  for (int r = 0; r < 8; r++) { gpio_init(ROW_PINS[r]); gpio_set_dir(ROW_PINS[r], GPIO_IN); gpio_pull_up(ROW_PINS[r]); }
  for (int e = 0; e < NUM_ENC; e++) encState[e] = 3;   // both open (at a detent)
  for (int n = 0; n < 8; n++) { scanMatrix(); delay(1); }
  for (int e = 0; e < NUM_ENC; e++) encCount[e] = 0;
  keyQHead = keyQTail = 0;
  for (int k = 1; k < NUM_KEYS; k++) ignoreKey[k] = keyDown[k];   // held at power-up: ignored until released
  add_repeating_timer_us(-1000, scanCb, nullptr, &scanTimer);

  analogReadResolution(12);
  for (int p = 0; p < 3; p++) potRaw[p] = potLinear(analogRead(POT_PINS[p]) / 4095.0f);
  for (int n = 0; n < 50; n++) { readPots(); delay(1); }
  for (int p = 0; p < 3; p++) potVal[p] = potPrev[p] = potRaw[p];
  rearmPots();                                          // the song's sound stays until a pot reaches it

  strip.begin();
  strip.clear();
  strip.show();
  oledSetup();
  bootIntro();
  drawScreen();
  lastSwap = g.swapCount;
  Serial.println("panel: keys, encoder clicks and pot moves are printed here");
}

// true if FUNC and ALT are held at power-up (read before uiSetup starts the scan)
bool uiFactoryKeysHeld() {
  for (int c = 0; c < 4; c++) { gpio_init(COL_PINS[c]); gpio_disable_pulls(COL_PINS[c]); gpio_put(COL_PINS[c], 0); gpio_set_dir(COL_PINS[c], GPIO_IN); }   // no pull-down: it would hold a pressed key's row half-low (ghost keys in the other columns)
  for (int r = 0; r < 8; r++) { gpio_init(ROW_PINS[r]); gpio_set_dir(ROW_PINS[r], GPIO_IN); gpio_pull_up(ROW_PINS[r]); }
  for (int n = 0; n < 8; n++) { scanMatrix(); delay(1); }
  return keyDown[K_FUNC] && keyDown[K_ALT];
}

static void printPart() {
  const SongData &s = curSong();
  int p = g.curPart;
  Serial.printf("song %d %s, part %d, %d bars\n", songNum() + 1, s.name, p + 1, s.bars[p]);
  static const char *const N[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
  for (int b = 0; b < partBars(s, p); b++)
    for (int v = 0; v < NUM_VOICES; v++) {
      Serial.printf(" bar %d %c:", b + 1, 'A' + v);
      for (int i = 0; i < NUM_STEPS; i++) {
        const Step &st = s.steps[p][b][v][i];
        uint8_t k = st.flags & ST_KIND;
        if (k == ST_REST) Serial.print("  -  ");
        else if (k == ST_TIE) Serial.print("  _  ");
        else Serial.printf(" %s%d%c%c", N[st.note % 12], st.note / 12 - 1,
                           st.flags & SF_ACCENT ? '!' : ' ', st.flags & SF_SLIDE ? '~' : ' ');
      }
      Serial.println();
    }
}

static void serialCommands() {
  while (Serial.available()) {
    int c = Serial.read();
    if (c == 'p') printPart();
    else if (c == 'l') {
      for (int i = 0; i < storageSongCount(); i++) Serial.printf("%3d %s\n", storageSongAt(i) + 1, storageSongName(storageSongAt(i)));
    } else if (c == 's') storageSaveAll();
    else if (c == 'w') webPrintStatus();
    else if (c == 'r') { Serial.println(g.playing ? "stop" : "play"); events.push(EV_PLAY_TOGGLE); }
    else if (c == '?') Serial.println("p = print the part, l = list the songs, s = save now, w = Wi-Fi / web page address, r = run / stop");
  }
}

void uiLoop() {
  static uint32_t lastPot = 0, lastLed = 0, lastScreen = 0, lastDbg = 0;
  uint32_t now = millis();
  processKeys();
  processEncoders();
#if DEMO_AUTOPLAY
  static bool demoStarted = false;
  if (!demoStarted && now > 2000) {
    demoStarted = true;
    if (!g.playing) events.push(EV_PLAY_TOGGLE);
    Serial.println("demo: play (pots ignored)");
  }
  (void)lastPot;
#else
  if (now != lastPot) { lastPot = now; readPots(); processPots(); }
#endif
  if (g.swapCount != lastSwap) {                      // a queued song started
    lastSwap = g.swapCount;
    rearmPots();
    Serial.printf("song %d %s\n", songNum() + 1, curSong().name);
  }
  storagePoll();
  serialCommands();
  if (now - lastLed >= 16) { lastLed = now; drawLeds(); }          // ~60 fps
  if (now - lastScreen >= 40 && !oledBusy()) { lastScreen = now; drawScreen(); }
  oledPump();

#if DEBUG_STATS
  if (now - lastDbg >= 2000) {
    lastDbg = now;
    Serial.printf("cpu avg %lu us / max %lu us per %d-sample block (budget %d us), underruns %lu, bpm %.1f%s\n",
                  (unsigned long)g.cpuAvgUs, (unsigned long)g.cpuMaxUs, AUDIO_BLOCK,
                  (int)(AUDIO_BLOCK * 1000000L / SAMPLE_RATE), (unsigned long)g.underruns,
                  g.extClock ? g.extBpm : paramToBpm(param(0, P_TEMPO)), g.extClock ? " (MIDI clock)" : "");
  }
#endif
  (void)lastDbg;
}
