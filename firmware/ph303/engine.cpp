// ============================================================================
//  Audio engine — runs on core 1
//  Two 303 voices (A and B) play the parts of the song, stepped by one shared
//  clock (internal or MIDI clock); drive, a tempo-synced delay and a plate
//  reverb; stereo out over I2S to the PCM5102A.
//  Talks to core 0 only via `g` and `events`.
// ============================================================================
#include <Arduino.h>
#include <I2S.h>
#include <hardware/uart.h>
#include "shared.h"

#define A303_FB_LIMIT 8.0f
// keep every per-sample function in SRAM: code running from flash stalls on
// XIP cache misses whenever core 0 evicts it
#define A303_RAM __attribute__((section(".time_critical.a303")))
#include "acid303.h"

static I2S i2s(OUTPUT);

// ---- per-voice state ---------------------------------------------------------
struct Voice {
  a303    v;
  bool    gateOpen;
  bool    holdForSlide;       // keep the gate open into the next step (slide or tie)
  bool    slideOn;            // the sounding note has SLIDE
  float   applied[NUM_VPARAMS];
  uint8_t noteStack[16];      // live MIDI notes (when stopped)
  int     noteCount;
  float   drvLP;              // distortion tone filter state
  float   drvX1, drvHP;       // distortion DC blocker state
};
static Voice tr[NUM_VOICES];

// ---- shared clock ----------------------------------------------------------------
static bool     playing     = false;
static int      tickInStep  = 0;     // 0..5 (24 ppqn, 6 ticks per 16th)
static float    tickPhase   = 0.0f;
static uint32_t extPos      = 0;     // MIDI clocks since the last Start
static uint32_t sampleClock = 0;
static uint32_t lastClockAt = 0;
static bool     extSeen     = false;
static bool     firstStep   = true;
static int      barIdx = 0, stepIdx = 0;

// ---- output gains (smoothed per block) -----------------------------------------
static float gainNow[NUM_VOICES] = { 0, 0 };
static float sendNow[NUM_VOICES] = { 0, 0 };
static float revNow = 0;

// ---- MIDI out (clock): straight to the UART, so core 0 never delays it ---------
static inline void midiOut(uint8_t b) {
#if MIDI_CLOCK_OUT
  if (uart_is_writable(uart0)) uart_get_hw(uart0)->dr = b;
#else
  (void)b;
#endif
}

// ---- delay -------------------------------------------------------------------------
// One mono line shared by both voices (per-voice send), synced to the tempo.
// Repeats are band-limited (~115 Hz .. 3.4 kHz) and soft-clipped in the loop, so
// they darken and can never run away. 64 K samples = 1.36 s; longer times halve.
#define DLY_SIZE 65536
#define DLY_MASK (DLY_SIZE - 1)
static int16_t  dlyBuf[DLY_SIZE];
static uint32_t dlyW = 0;
static float    dlyLen = 9000.0f;          // current delay in samples (glides to the target)
static float    dlyLP = 0, dlyHP = 0;
static bool     dlyWasOn = false;
static int32_t  dlyTail = 0;               // samples left before an idle delay is switched off
static float    extTickLen = 1000.0f;      // samples per MIDI clock tick (smoothed)

// ---- reverb ------------------------------------------------------------------------
// A small, dark plate (Dattorro's figure-of-eight tank), run at half the sample
// rate: it is cut above ~5 kHz anyway. Mono in (after the delay), stereo out.
// The bass is kept out of it (~150 Hz high-pass on the input).
#define RV_RATE (SAMPLE_RATE / 2)
#define RV_LEN(n) ((int)((n) * (float)RV_RATE / 29761.0f + 0.5f))
struct RvLine {
  float *buf; int len; int w;
  inline float A303_RAM out() const { return buf[w]; }                 // the oldest sample (len ago)
  inline float A303_RAM tap(int d) const { int i = w - d; if (i < 0) i += len; return buf[i]; }
  inline void  A303_RAM push(float x) { buf[w] = x; if (++w >= len) w = 0; }
};
static float rvMem[RV_LEN(142) + RV_LEN(107) + RV_LEN(379) + RV_LEN(277) + RV_LEN(672) + RV_LEN(4453) +
                   RV_LEN(1800) + RV_LEN(3720) + RV_LEN(908) + RV_LEN(4217) + RV_LEN(2656) + RV_LEN(3163)];
static RvLine rvIn[4], rvApL, rvDL1, rvApL2, rvDL2, rvApR, rvDR1, rvApR2, rvDR2;
static float  rvBw = 0, rvHp = 0, rvDampL = 0, rvDampR = 0, rvEndL = 0, rvEndR = 0;
static float  rvOutL = 0, rvOutR = 0, rvPrevL = 0, rvPrevR = 0, rvAcc = 0;
static bool   rvOdd = false;
static int32_t rvTail = 0;
#define RV_DECAY 0.43f                     // ~1.5 s to -60 dB
#define RV_DAMP  0.73f                     // one-pole low-pass in the tank, ~5 kHz at 24 kHz
#define RV_BW    0.73f                     // the same on the input

static void rvInit() {
  float *p = rvMem;
  auto mk = [&](RvLine &l, int n) { l.buf = p; l.len = RV_LEN(n); l.w = 0; p += l.len; };
  mk(rvIn[0], 142); mk(rvIn[1], 107); mk(rvIn[2], 379); mk(rvIn[3], 277);
  mk(rvApL, 672); mk(rvDL1, 4453); mk(rvApL2, 1800); mk(rvDL2, 3720);
  mk(rvApR, 908); mk(rvDR1, 4217); mk(rvApR2, 2656); mk(rvDR2, 3163);
  memset(rvMem, 0, sizeof(rvMem));
}

// all-pass: H = (g + z^-N) / (1 + g z^-N); the line holds the inner signal
static inline float A303_RAM rvAp(RvLine &l, float x, float gn) {
  float d = l.out();
  float v = x - gn * d;
  l.push(v);
  return d + gn * v;
}

// one reverb sample at RV_RATE
static inline void A303_RAM rvTick(float x) {
  rvBw += RV_BW * (x - rvBw);                            // input low-pass
  rvHp += 0.039f * (rvBw - rvHp);                        // ~150 Hz
  float s = rvBw - rvHp;
  s = rvAp(rvIn[0], s, 0.75f);
  s = rvAp(rvIn[1], s, 0.75f);
  s = rvAp(rvIn[2], s, 0.625f);
  s = rvAp(rvIn[3], s, 0.625f);
  // left half of the tank
  float l = s + RV_DECAY * rvEndR;
  l = rvAp(rvApL, l, -0.7f);
  float dl = rvDL1.out(); rvDL1.push(l);
  rvDampL += RV_DAMP * (dl - rvDampL);
  l = rvAp(rvApL2, rvDampL * RV_DECAY, 0.5f);
  float endL = rvDL2.out(); rvDL2.push(l);
  // right half
  float r = s + RV_DECAY * rvEndL;
  r = rvAp(rvApR, r, -0.7f);
  float dr = rvDR1.out(); rvDR1.push(r);
  rvDampR += RV_DAMP * (dr - rvDampR);
  r = rvAp(rvApR2, rvDampR * RV_DECAY, 0.5f);
  float endR = rvDR2.out(); rvDR2.push(r);
  rvEndL = endL; rvEndR = endR;
  // output taps (Dattorro's, scaled to this rate)
  rvOutL = 0.5f * (rvDR1.tap(RV_LEN(266)) + rvDR1.tap(RV_LEN(2974)) - rvApR2.tap(RV_LEN(1913)) + rvDR2.tap(RV_LEN(1996))
                 - rvDL1.tap(RV_LEN(1990)) - rvApL2.tap(RV_LEN(187)) - rvDL2.tap(RV_LEN(1066)));
  rvOutR = 0.5f * (rvDL1.tap(RV_LEN(353)) + rvDL1.tap(RV_LEN(3627)) - rvApL2.tap(RV_LEN(1228)) + rvDL2.tap(RV_LEN(2673))
                 - rvDR1.tap(RV_LEN(2111)) - rvApR2.tap(RV_LEN(335)) - rvDR2.tap(RV_LEN(121)));
}

// smooth saturator: ~linear near 0, reaches +/-1 at +/-3 (rational tanh approximation)
static inline float A303_RAM sat(float x) {
  if (x >  3.0f) return  1.0f;
  if (x < -3.0f) return -1.0f;
  float x2 = x * x;
  return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline int clampNote(int n) { return n < 0 ? 0 : (n > 127 ? 127 : n); }

static void applyParams(Voice &t, int vi, bool force) {
  for (int i = 0; i < NUM_VPARAMS; i++) {
    float p = g.vparams[vi][i];
    if (!force && p == t.applied[i]) continue;
    t.applied[i] = p;
    switch (i) {
      case P_CUTOFF: a303_set_cutoff(&t.v, 120.0f * powf(50.0f, p)); break;     // 120 Hz - 6 kHz
      case P_RESO:   a303_set_resonance(&t.v, p * 130.0f); break;              // past 100 %: self-oscillation
      case P_ENVMOD: a303_set_env_mod(&t.v, p * 100.0f); break;
      case P_DECAY:  a303_set_decay(&t.v, 200.0f * powf(10.0f, p)); break;
      case P_ACCENT: a303_set_accent(&t.v, p * 100.0f); break;
      case P_WAVE:   a303_set_waveform(&t.v, p < 0.5f ? 0.0f : 1.0f); break;   // saw / square
      case P_SUB:    a303_set_sub(&t.v, p); break;
      case P_TUNING:                              // +/- 1 semitone
        a303_set_tuning(&t.v, 440.0f * a303_exp2((p - 0.5f) * (2.0f / 12.0f)));
        break;
    }
  }
}

// target gain of each voice: A/B mix (DJ-style: both full in the middle) x volume
static void targetGains(float out[NUM_VOICES]) {
  float vol = g.gparams[P_VOLUME - NUM_VPARAMS];
  float master = vol < 0.01f ? 0.0f : a303_exp2(-40.0f * (1.0f - vol) * 0.16609640f);  // dB -> gain
  float m = g.gparams[P_MIX - NUM_VPARAMS];
  out[0] = master * fminf(1.0f, 2.0f * (1.0f - m));
  out[1] = master * fminf(1.0f, 2.0f * m);
}

// ---- sequencer -------------------------------------------------------------------
static void closeGate(Voice &t) {
  if (t.gateOpen) a303_release(&t.v);
  t.gateOpen = false;
  t.holdForSlide = false;
}

// end of the playing part's loop: a queued song (at its first part), else a queued part
static void loopEnd() {
  // take the queued song and clear the queue in one step: the panel may queue another meanwhile
  int q = __atomic_exchange_n((int8_t *)&g.queuedBuf, (int8_t)-1, __ATOMIC_SEQ_CST);
  if (q >= 0 && q < NUM_BUFS) {
    SongData &old = curSong();
    if (soundDiffers(old)) g.soundEdited[g.curBuf] = 1;
    soundToSong(old);                             // the old song keeps its sound as it was played
    g.curBuf = q;
    songToSound(curSong());
    int first = 0;
    while (first < NUM_PARTS - 1 && curSong().bars[first] == 0) first++;
    g.curPart = first;
    g.pendingPart = -1;
    g.swapCount = g.swapCount + 1;
  } else if (g.pendingPart >= 0) {
    g.curPart = g.pendingPart;
    g.pendingPart = -1;
  }
}

// play step stepIdx of bar barIdx (303 rules: TIE holds the sounding note, a
// tie after a rest is a rest; a SLIDE note glides into the next note)
static void playStep(Voice &t, int vi) {
  const SongData &s = curSong();
  int part = g.curPart < NUM_PARTS ? g.curPart : 0;
  int bars = partBars(s, part);
  if (barIdx >= bars) barIdx = 0;
  const Step &st = s.steps[part][barIdx][vi][stepIdx];
  uint8_t kind = st.flags & ST_KIND;
  if (kind == ST_NOTE) {
    int note = clampNote(st.note + g.transpose);
    bool acc = st.flags & SF_ACCENT;
    if (t.holdForSlide && t.gateOpen) a303_slide(&t.v, note, acc);
    else                              a303_trigger(&t.v, note, acc);
    t.gateOpen = true;
    t.slideOn = st.flags & SF_SLIDE;
  } else if (kind != ST_TIE || !t.gateOpen) {
    closeGate(t); t.slideOn = false;
  }
  // the next step (in this part's loop)
  int ns = stepIdx + 1, nb = barIdx;
  if (ns >= NUM_STEPS) { ns = 0; if (++nb >= bars) nb = 0; }
  uint8_t nk = s.steps[part][nb][vi][ns].flags & ST_KIND;
  t.holdForSlide = t.gateOpen && (nk == ST_TIE || (t.slideOn && nk == ST_NOTE));
}

static void advanceSteps() {
  if (firstStep) { barIdx = 0; stepIdx = 0; firstStep = false; }
  else if (++stepIdx >= NUM_STEPS) {
    stepIdx = 0;
    if (++barIdx >= partBars(curSong(), g.curPart)) { barIdx = 0; loopEnd(); }
  }
  for (int vi = 0; vi < NUM_VOICES; vi++) playStep(tr[vi], vi);
  g.playStep = stepIdx;
  g.playBar = barIdx;
}

static void seqTick() {
  if (tickInStep == 0) advanceSteps();
  else if (tickInStep == 3)                      // 50% gate
    for (int vi = 0; vi < NUM_VOICES; vi++) if (!tr[vi].holdForSlide) closeGate(tr[vi]);
  tickInStep = (tickInStep + 1) % 6;
  g.tickCount = g.tickCount + 1;
  if (!g.extClock) midiOut(0xF8);
}

static void startSeq(bool fromMidiStart) {
  playing = true;
  g.tickCount = 0;
  firstStep = true;
  for (int vi = 0; vi < NUM_VOICES; vi++) {
    Voice &t = tr[vi];
    t.noteCount = 0;
    closeGate(t);
    t.slideOn = false;
  }
  if (g.extClock && !fromMidiStart) {
    // join a running MIDI clock in step with its bar
    int s = (int)((extPos / 6) % NUM_STEPS) - ((extPos % 6) == 0 ? 1 : 0);
    barIdx = 0;
    stepIdx = s < 0 ? NUM_STEPS - 1 : s;
    firstStep = false;
    if (s < 0) { barIdx = partBars(curSong(), g.curPart) - 1; }
    tickInStep = extPos % 6;
  } else {
    tickInStep = 0; tickPhase = 1.0f;            // internal: fire tick 0 on the next sample
  }
  if (!g.extClock) midiOut(0xFA);
  g.playing = true;
}

static void stopSeq() {
  if (playing && !g.extClock) midiOut(0xFC);
  playing = false;
  for (int vi = 0; vi < NUM_VOICES; vi++) closeGate(tr[vi]);
  g.playStep = -1;
  g.playBar = -1;
  g.pendingPart = -1;
  g.playing = false;
}

// ---- live notes (MIDI in) ---------------------------------------------------------
static void liveNoteOn(Voice &t, uint8_t note, uint8_t vel) {
  if (playing) {
#if MIDI_TRANSPOSE_ROOT
    g.transpose = (int8_t)constrain((int)note - MIDI_TRANSPOSE_ROOT, -24, 24);
#endif
    return;
  }
  bool acc = vel >= 100;
  if (t.noteCount == 0) a303_trigger(&t.v, note, acc);
  else                  a303_slide(&t.v, note, acc);
  for (int i = 0; i < t.noteCount; i++)           // push (remove duplicates first)
    if (t.noteStack[i] == note) { memmove(&t.noteStack[i], &t.noteStack[i + 1], t.noteCount - i - 1); t.noteCount--; break; }
  if (t.noteCount < (int)sizeof(t.noteStack)) t.noteStack[t.noteCount++] = note;
  t.gateOpen = true;
}

static void liveNoteOff(Voice &t, uint8_t note) {
  if (playing) return;
  for (int i = 0; i < t.noteCount; i++)
    if (t.noteStack[i] == note) { memmove(&t.noteStack[i], &t.noteStack[i + 1], t.noteCount - i - 1); t.noteCount--; break; }
  if (t.noteCount == 0) { if (t.gateOpen) a303_release(&t.v); t.gateOpen = false; }
  else a303_set_pitch(&t.v, t.noteStack[t.noteCount - 1]);     // slide back
}

// ---- events from core 0 -----------------------------------------------------------
static void handleEvents() {
  Event e;
  while (events.pop(e)) {
    Voice &t = tr[e.c < NUM_VOICES ? e.c : 0];
    switch (e.type) {
      case EV_PLAY_TOGGLE: if (playing) stopSeq(); else startSeq(false); break;
      case EV_STOP:        stopSeq(); break;
      case EV_MIDI_START:
        g.extClock = true; extSeen = true; lastClockAt = sampleClock; extPos = 0;
        startSeq(true);
        break;
      case EV_MIDI_CONTINUE:
        g.extClock = true; extSeen = true; lastClockAt = sampleClock;
        if (!playing) { playing = true; g.playing = true; }
        break;
      case EV_MIDI_STOP:   stopSeq(); break;
      case EV_MIDI_CLOCK:
        if (extSeen) {                                         // tempo estimate for the delay
          uint32_t iv = sampleClock - lastClockAt;
          if (iv > 0 && iv < SAMPLE_RATE / 4) extTickLen += ((float)iv - extTickLen) * 0.05f;
          g.extBpm = 60.0f * SAMPLE_RATE / (24.0f * extTickLen);
        }
        g.extClock = true; extSeen = true; lastClockAt = sampleClock;
        if (playing) seqTick();
        extPos++;
        break;
      case EV_NOTE_ON:  liveNoteOn(t, e.a, e.b); break;
      case EV_NOTE_OFF: liveNoteOff(t, e.a); break;
      case EV_ALL_NOTES_OFF:
        for (int vi = 0; vi < NUM_VOICES; vi++) { tr[vi].noteCount = 0; if (!playing) closeGate(tr[vi]); }
        break;
      case EV_PITCH_BEND: {
        int v = ((int)e.b << 7 | e.a) - 8192;               // +/- 2 semitones
        t.v.pitchBend = a303_exp2((v / 8192.0f) * (2.0f / 12.0f));
        break;
      }
    }
  }
}

// ---- audio rendering -------------------------------------------------------------
static inline int16_t A303_RAM toPcm(float y) {
  y *= OUTPUT_GAIN;
  // soft limiter: linear up to ~0.5, smoothly saturates towards 1
  if (y > 1.5f) y = 1.0f;
  else if (y < -1.5f) y = -1.0f;
  else y = y - (4.0f / 27.0f) * y * y * y;
  return (int16_t)(y * 32000.0f);
}

static void __attribute__((noinline)) __not_in_flash_func(renderBlock)(int16_t *outL, int16_t *outR) {
  const bool internal = !g.extClock;
  const float tickInc = paramToBpm(g.gparams[P_TEMPO - NUM_VPARAMS]) * 24.0f / (60.0f * SAMPLE_RATE);

  // per-voice gain ramps across the block (no zipper noise when mixing)
  float target[NUM_VOICES], gain[NUM_VOICES], dg[NUM_VOICES];
  float send[NUM_VOICES], ds[NUM_VOICES];
  bool  run[NUM_VOICES];
  targetGains(target);
  // distortion: drive gain, level normalisation and a tone filter that closes with drive
  bool  drvOn[NUM_VOICES];
  float drvK[NUM_VOICES], drvNorm[NUM_VOICES], drvA[NUM_VOICES], drvB[NUM_VOICES], drvB0[NUM_VOICES];
  bool  anySend = false;
  for (int vi = 0; vi < NUM_VOICES; vi++) {
    gain[vi] = gainNow[vi];
    dg[vi] = (target[vi] - gain[vi]) * (1.0f / AUDIO_BLOCK);
    run[vi] = gain[vi] > 0.0f || target[vi] > 0.0f;        // fully muted voices cost nothing
    gainNow[vi] = target[vi];

    float d = g.vparams[vi][P_DRIVE];
    drvOn[vi]   = d > 0.002f;
    drvK[vi]    = 1.0f + 12.0f * d + 110.0f * d * d * d;    // up to ~120x into the clipper (near square)
    drvB[vi]    = 0.6f * d;                                 // asymmetry: even harmonics, more grit
    drvB0[vi]   = sat(drvB[vi]);
    drvNorm[vi] = 0.75f / (sat(drvK[vi] * 0.75f + drvB[vi]) - drvB0[vi]);  // a typical peak keeps its level
    drvA[vi]    = 1.0f - 0.25f * d;                         // one-pole low-pass, ~10 kHz at full drive

    float st = run[vi] ? g.vparams[vi][P_DSEND] : 0.0f;
    send[vi] = sendNow[vi];
    ds[vi] = (st - send[vi]) * (1.0f / AUDIO_BLOCK);
    sendNow[vi] = st;
    if (st > 0.0f || send[vi] > 0.0f) anySend = true;
  }

  // delay: target length from the tempo (internal or MIDI clock) and the division
  if (anySend) dlyTail = 12 * SAMPLE_RATE;                  // keep running for the tail
  const bool dlyOn = dlyTail > 0;
  float dlyTarget = 0, fb = 0;
  if (dlyOn) {
    float tickLen = internal ? 1.0f / tickInc : extTickLen;
    dlyTarget = DELAY_SIXTEENTHS[delayDivision(g.gparams[P_DTIME - NUM_VPARAMS])] * 6.0f * tickLen;
    while (dlyTarget > DLY_SIZE - 4) dlyTarget *= 0.5f;
    if (dlyTarget < 32.0f) dlyTarget = 32.0f;
    fb = g.gparams[P_DFB - NUM_VPARAMS] * 0.85f;
    if (dlyTail == 12 * SAMPLE_RATE && !dlyWasOn) dlyLen = dlyTarget;   // no glide on switch-on
    dlyTail -= AUDIO_BLOCK;
  }
  dlyWasOn = dlyOn;

  // reverb: level ramps across the block; runs while there is level or a tail
  float rvT = g.gparams[P_REVERB - NUM_VPARAMS];
  rvT = rvT * rvT;                                          // more room at the low end of the knob
  float rv = revNow, drv = (rvT - rv) * (1.0f / AUDIO_BLOCK);
  revNow = rvT;
  if (rvT > 0.0f || rv > 0.0f) rvTail = 4 * SAMPLE_RATE;
  const bool rvOn = rvTail > 0;
  if (rvOn) rvTail -= AUDIO_BLOCK;

  for (int i = 0; i < AUDIO_BLOCK; i++) {
    if (playing && internal) {
      tickPhase += tickInc;
      if (tickPhase >= 1.0f) { tickPhase -= 1.0f; seqTick(); }
    }
    float y = 0.0f, sendIn = 0.0f;
    for (int vi = 0; vi < NUM_VOICES; vi++) {
      Voice &t = tr[vi];
      gain[vi] += dg[vi];
      send[vi] += ds[vi];
      if (!run[vi]) continue;
      float v = a303_tick(&t.v);
      if (drvOn[vi]) {
        float s = (sat(v * 0.5f * drvK[vi] + drvB[vi]) - drvB0[vi]) * drvNorm[vi] * 2.0f;
        t.drvLP += drvA[vi] * (s - t.drvLP);
        t.drvHP = t.drvLP - t.drvX1 + 0.995f * t.drvHP;    // DC blocker (~40 Hz): asymmetry adds DC
        t.drvX1 = t.drvLP;
        v = t.drvHP;
      }
      v *= gain[vi];
      y += v;
      sendIn += v * send[vi];
    }
    if (dlyOn) {
      dlyLen += (dlyTarget - dlyLen) * 0.0002f;              // ~100 ms glide (tape-like)
      float rp = (float)(dlyW + DLY_SIZE) - dlyLen;          // always positive
      int   ri = (int)rp;
      float fr = rp - (float)ri;
      float b0 = dlyBuf[ri & DLY_MASK], b1 = dlyBuf[(ri + 1) & DLY_MASK];
      float rd = (b0 + fr * (b1 - b0)) * (1.0f / 32767.0f);
      dlyLP += 0.35f * (rd - dlyLP);                          // ~3.4 kHz
      dlyHP += 0.015f * (dlyLP - dlyHP);                      // ~115 Hz
      float wet = dlyLP - dlyHP;
      dlyBuf[dlyW] = (int16_t)(sat(0.5f * sendIn + fb * wet) * 32767.0f);
      dlyW = (dlyW + 1) & DLY_MASK;
      y += 1.4f * wet;
    }
    float l = y, r = y;
    if (rvOn) {
      rv += drv;
      rvAcc += y * rv;
      if (rvOdd) {                                           // every 2nd sample: one reverb tick
        rvPrevL = rvOutL; rvPrevR = rvOutR;
        rvTick(rvAcc * 0.5f);
        rvAcc = 0;
        l += rvOutL; r += rvOutR;
      } else {                                               // in between: halfway
        l += 0.5f * (rvPrevL + rvOutL); r += 0.5f * (rvPrevR + rvOutR);
      }
      rvOdd = !rvOdd;
    }
    outL[i] = toPcm(l);
    outR[i] = toPcm(r);
  }
  sampleClock += AUDIO_BLOCK;
}

// Flash writes pause core 1. The I2S DMA keeps replaying what is queued, so
// the queue must hold silence first: fade out, then confirm after 10 blocks.
void audioMute(bool on) {
  if (on) {
    g.muteReq = true;
    uint32_t t0 = millis();
    while (!g.muted && millis() - t0 < 100) delay(1);
  } else {
    g.muteReq = false;                                     // fades back in
  }
}

void engineSetup() {
#if defined(__ARM_FP)
  // flush denormals to zero on this core (FPSCR.FZ)
  uint32_t fpscr;
  __asm volatile("vmrs %0, fpscr" : "=r"(fpscr));
  fpscr |= (1u << 24);
  __asm volatile("vmsr fpscr, %0" :: "r"(fpscr));
#endif
  a303_init_tables();                    // shared by both voices
  rvInit();
  for (int vi = 0; vi < NUM_VOICES; vi++) {
    Voice &t = tr[vi];
    memset(&t, 0, sizeof(t));
    a303_init(&t.v, SAMPLE_RATE);
    t.v.ampScaler = 1.0f;                // level is set by the mixer
    applyParams(t, vi, true);
  }
  g.playStep = -1; g.playBar = -1;

  i2s.setBCLK(I2S_BCK_PIN);              // LCK = BCK + 1
  i2s.setDATA(I2S_DIN_PIN);
  i2s.setBitsPerSample(16);
  i2s.setBuffers(6, AUDIO_BLOCK);
  i2s.begin(SAMPLE_RATE);
}

void engineLoop() {
  static int16_t bufL[AUDIO_BLOCK], bufR[AUDIO_BLOCK];
  static uint32_t acc = 0, cnt = 0, mx = 0;

  handleEvents();

  // MIDI clock timeout: back to the internal clock after 500 ms of silence
  if (g.extClock && (g.clockMode == CLOCK_INTERNAL || sampleClock - lastClockAt > SAMPLE_RATE / 2)) {
    g.extClock = false;
    if (playing && extSeen) stopSeq();
    extSeen = false;
  }

  for (int vi = 0; vi < NUM_VOICES; vi++) applyParams(tr[vi], vi, false);

  uint32_t t0 = micros();
  renderBlock(bufL, bufR);
  uint32_t dt = micros() - t0;
  acc += dt; cnt++; if (dt > mx) mx = dt;
  static int peak = 0;
  for (int i = 0; i < AUDIO_BLOCK; i++) { int a = abs(bufL[i]); if (a > peak) peak = a; }
  if (cnt >= 1500) { g.cpuAvgUs = acc / cnt; g.cpuMaxUs = mx; g.outPeak = peak; acc = cnt = mx = 0; peak = 0; }

  // muting for a flash write (see audioMute)
  {
    static float lvl = 1.0f;
    static int silentBlocks = 0;
    float target = g.muteReq ? 0.0f : 1.0f;
    for (int i = 0; i < AUDIO_BLOCK; i++) {
      lvl += (target - lvl) * 0.004f;                        // ~5 ms
      bufL[i] = (int16_t)(bufL[i] * lvl);
      bufR[i] = (int16_t)(bufR[i] * lvl);
    }
    if (g.muteReq && lvl < 0.001f) { if (silentBlocks < 100) silentBlocks++; }
    else silentBlocks = 0;
    g.muted = silentBlocks > 10;
  }
  if (i2s.getUnderflow()) g.underruns = g.underruns + 1;
  for (int i = 0; i < AUDIO_BLOCK; i++) i2s.write16(bufL[i], bufR[i]);   // waits while the queue is full
}
