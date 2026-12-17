/* ============================================================================
 *  acid303.h — TB-303 voice, a single-precision port of Robin Schmidt's Open303
 *
 *  Open303 (c) 2009 Robin Schmidt, MIT license — https://github.com/RobinSchmidt/Open303
 *  Port changes:
 *    - double -> float throughout (RP2350 FPU is single precision)
 *    - the 12th-order elliptic anti-alias filter is run as 6 biquad sections
 *      (the direct form in the original is unstable in float)
 *    - mip-mapped wavetables cut to the 7 octaves a bassline can reach
 *    - the voice has no built-in sequencer / note list; the engine drives
 *      a303_trigger / a303_slide / a303_release directly
 *    - optional soft-clip in the filter feedback path keeps float math bounded
 *      at 100% resonance
 *
 *  Plain C (compiles as C or C++) so it can be tested on a host PC.
 *
 *  ---------------------------------------------------------------------------
 *  The MIT License
 *
 *  Copyright (c) 2009 Robin Schmidt (www.rs-met.com)
 *
 *  Permission is hereby granted, free of charge, to any person obtaining a copy
 *  of this software and associated documentation files (the "Software"), to deal
 *  in the Software without restriction, including without limitation the rights
 *  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *  copies of the Software, and to permit persons to whom the Software is
 *  furnished to do so, subject to the following conditions:
 *
 *  The above copyright notice and this permission notice shall be included in
 *  all copies or substantial portions of the Software.
 *
 *  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 *  THE SOFTWARE.
 * ==========================================================================*/
#ifndef ACID303_H
#define ACID303_H

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef A303_RAM
#define A303_RAM            /* e.g. __not_in_flash_func on the Pico */
#endif

#ifndef A303_OS
#define A303_OS          2       /* oversampling factor for osc + filter: 2 or 4 */
#endif
#define A303_TLEN        2048    /* wavetable length                     */
#define A303_NTABLES     7       /* mip-map levels (octaves)             */
#define A303_PI          3.14159265358979f

/* ---------------------------------------------------------------- tables */
/* [waveform 0=saw303 1=square303][mip level][samples + 4 guard] */
static float a303_tables[2][A303_NTABLES][A303_TLEN + 4];

static void a303_fft(float *re, float *im, int n, int inverse)
{
  int i, j, k, len;
  for (i = 1, j = 0; i < n; i++) {            /* bit reversal */
    int bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t;
                 t = im[i]; im[i] = im[j]; im[j] = t; }
  }
  for (len = 2; len <= n; len <<= 1) {
    double ang = 2.0 * 3.14159265358979323846 / len * (inverse ? 1 : -1);
    float wr = (float)cos(ang), wi = (float)sin(ang);
    for (i = 0; i < n; i += len) {
      float cr = 1.0f, ci = 0.0f;
      for (k = 0; k < len / 2; k++) {
        int a = i + k, b = i + k + len / 2;
        float tr = re[b] * cr - im[b] * ci;
        float ti = re[b] * ci + im[b] * cr;
        re[b] = re[a] - tr; im[b] = im[a] - ti;
        re[a] += tr;        im[a] += ti;
        float ncr = cr * wr - ci * wi;
        ci = cr * wi + ci * wr; cr = ncr;
      }
    }
  }
}

/* Build band-limited copies of the prototype (one octave per level),
 * like MipMappedWaveTable::generateMipMap(). Returns 0 on alloc failure. */
static int a303_build_mipmap(float (*set)[A303_TLEN + 4], const float *proto)
{
  const int N = A303_TLEN;
  float *sr = (float *)malloc(sizeof(float) * N * 4);
  if (!sr) return 0;
  float *si = sr + N, *tr = sr + 2 * N, *ti = sr + 3 * N;
  int t, i;
  for (i = 0; i < N; i++) { sr[i] = proto[i]; si[i] = 0.0f; set[0][i] = proto[i]; }
  a303_fft(sr, si, N, 0);
  sr[0] = si[0] = 0.0f;                /* remove DC and Nyquist like the original */
  sr[N / 2] = si[N / 2] = 0.0f;
  for (t = 1; t < A303_NTABLES; t++) {
    int cutBin = N >> (t + 1);          /* keep harmonics below N/2^(t+1) */
    for (i = 0; i < N; i++) {
      int h = i <= N / 2 ? i : N - i;
      int keep = h < cutBin;
      tr[i] = keep ? sr[i] : 0.0f;
      ti[i] = keep ? si[i] : 0.0f;
    }
    a303_fft(tr, ti, N, 1);
    for (i = 0; i < N; i++) set[t][i] = tr[i] / N;
  }
  for (t = 0; t < A303_NTABLES; t++)
    for (i = 0; i < 4; i++) set[t][N + i] = set[t][i];
  free(sr);
  return 1;
}

static int a303_init_tables(void)
{
  const int N = A303_TLEN;
  float *proto = (float *)malloc(sizeof(float) * N);
  if (!proto) return 0;
  int n, N1 = (int)lrintf(0.5f * (N - 1));
  int N2 = N - N1;
  float s1 = 1.0f / (N1 - 1), s2 = 1.0f / N2;

  /* SAW303: rising ramp (fillWithSaw303) */
  for (n = 0; n < N1; n++) proto[n] = s1 * n;
  for (n = N1; n < N; n++) proto[n] = -1.0f + s2 * (n - N1);
  if (!a303_build_mipmap(a303_tables[0], proto)) { free(proto); return 0; }

  /* SQUARE303: tanh-shaped saw, shifted 180 degrees (fillWithSquare303) */
  {
    const float drive = 69.98420f;   /* dB2amp(36.9) */
    const float offset = 4.37f;
    float *tmp = (float *)malloc(sizeof(float) * N);
    if (!tmp) { free(proto); return 0; }
    for (n = 0; n < N; n++) tmp[n] = -tanhf(drive * proto[n] + offset);
    int shift = N / 2;
    for (n = 0; n < N; n++) proto[(n + shift) % N] = tmp[n];
    free(tmp);
  }
  int ok = a303_build_mipmap(a303_tables[1], proto);
  free(proto);
  return ok;
}

/* ------------------------------------------------------- small filters */
typedef struct { float b0, b1, a1, x1, y1; } a303_onepole;

static inline float A303_RAM a303_onepole_tick(a303_onepole *f, float in)
{
  float y = f->b0 * in + f->b1 * f->x1 + f->a1 * f->y1;
  f->x1 = in; f->y1 = y;
  return y;
}
static void a303_onepole_hp(a303_onepole *f, float fc, float fs)
{
  float x = expf(-2.0f * A303_PI * fc / fs);
  f->b0 = 0.5f * (1 + x); f->b1 = -f->b0; f->a1 = x;
}
static void a303_onepole_ap(a303_onepole *f, float fc, float fs)
{
  float t = tanf(A303_PI * fc / fs);
  float x = (t - 1.0f) / (t + 1.0f);
  f->b0 = x; f->b1 = 1.0f; f->a1 = -x;
}

/* rosic BiquadFilter: y = b0 x + b1 x1 + b2 x2 + a1 y1 + a2 y2 */
typedef struct { float b0, b1, b2, a1, a2, x1, x2, y1, y2; } a303_biquad;

static inline float A303_RAM a303_biquad_tick(a303_biquad *f, float in)
{
  float y = f->b0 * in + f->b1 * f->x1 + f->b2 * f->x2 + f->a1 * f->y1 + f->a2 * f->y2;
  f->x2 = f->x1; f->x1 = in; f->y2 = f->y1; f->y1 = y;
  return y;
}
static void a303_biquad_lp12(a303_biquad *f, float freq, float q, float fs)
{
  float w = 2.0f * A303_PI * freq / fs, s = sinf(w), c = cosf(w);
  float alpha = s / (2.0f * q), scale = 1.0f / (1.0f + alpha);
  f->a1 = 2.0f * c * scale; f->a2 = (alpha - 1.0f) * scale;
  f->b1 = (1.0f - c) * scale; f->b0 = 0.5f * f->b1; f->b2 = f->b0;
}
static void a303_biquad_notch(a303_biquad *f, float freq, float bw, float fs)
{
  float w = 2.0f * A303_PI * freq / fs, s = sinf(w), c = cosf(w);
  float alpha = s * sinhf(0.5f * logf(2.0f) * bw * w / s), scale = 1.0f / (1.0f + alpha);
  f->a1 = 2.0f * c * scale; f->a2 = (alpha - 1.0f) * scale;
  f->b0 = scale; f->b1 = -2.0f * c * scale; f->b2 = scale;
}

#if A303_OS == 4
/* Elliptic quarter-band anti-alias lowpass as 6 biquads (TDF-II).
 * Converted from EllipticQuarterBandFilter with scipy.signal.tf2sos. */
#define A303_AA_N 6
static float a303_aa_sos[A303_AA_N][5] = {   /* b0 b1 b2 a1 a2 - not const: keeps it in RAM, not flash */
  {1.3671732100e-04f,  1.8695892579e-04f, 1.3671732100e-04f, -1.5863116559e+00f, 6.4282028140e-01f},
  {1.0000000000e+00f, -3.7140354711e-01f, 1.0000000000e+00f, -1.5620957226e+00f, 7.1615708784e-01f},
  {1.0000000000e+00f, -1.0298242816e+00f, 1.0000000000e+00f, -1.5310700890e+00f, 8.1309516633e-01f},
  {1.0000000000e+00f, -1.2676403937e+00f, 1.0000000000e+00f, -1.5080939976e+00f, 8.9315821803e-01f},
  {1.0000000000e+00f, -1.3628794779e+00f, 1.0000000000e+00f, -1.4983265470e+00f, 9.4752881661e-01f},
  {1.0000000000e+00f, -1.3980247164e+00f, 1.0000000000e+00f, -1.5032624531e+00f, 9.8437474069e-01f},
};
#elif A303_OS == 2
/* 2x: 10th-order elliptic lowpass at 96 kHz as 5 biquads (TDF-II): 0.1 dB
 * ripple to 19.5 kHz, at least -70 dB from 24 kHz (scipy.signal.ellip(10, .1, 70, 19500)).
 * Half the cost of 4x, so two voices plus effects fit the audio budget. */
#define A303_AA_N 5
static float a303_aa_sos[A303_AA_N][5] = {   /* b0 b1 b2 a1 a2 - not const: keeps it in RAM, not flash */
  {6.5731789598e-03f, 1.1303353940e-02f, 6.5731789598e-03f, -1.0662349112e+00f, 3.3605726411e-01f},
  {1.0000000000e+00f, 5.9841019420e-01f, 1.0000000000e+00f, -8.8364951384e-01f, 5.4683198744e-01f},
  {1.0000000000e+00f, -3.4651668800e-02f, 1.0000000000e+00f, -6.9984575268e-01f, 7.6243119383e-01f},
  {1.0000000000e+00f, -2.8973951721e-01f, 1.0000000000e+00f, -5.9429660483e-01f, 8.9627398511e-01f},
  {1.0000000000e+00f, -3.7821971380e-01f, 1.0000000000e+00f, -5.5627197515e-01f, 9.7140414369e-01f},
};
#else
#error "A303_OS must be 2 or 4"
#endif
typedef struct { float z[A303_AA_N][2]; } a303_aa;

static inline float A303_RAM a303_aa_tick(a303_aa *f, float x)
{
  for (int s = 0; s < A303_AA_N; s++) {
    const float *c = a303_aa_sos[s];
    float y = c[0] * x + f->z[s][0];
    f->z[s][0] = c[1] * x - c[3] * y + f->z[s][1];
    f->z[s][1] = c[2] * x - c[4] * y;
    x = y;
  }
  return x;
}

/* ------------------------------------------------- TeeBee (diode ladder) */
typedef struct {
  float b0, k, g;
  float y1, y2, y3, y4;
  float cutoff, resSkewed, twoPiOverFs;
  a303_onepole fbHp;
} a303_teebee;

static void A303_RAM a303_teebee_coeffs(a303_teebee *f)
{
  /* calculateCoefficientsApprox4(), TB_303 mode (mystran & kunn) */
  float wc = f->twoPiOverFs * f->cutoff;
  float r  = f->resSkewed;
  float fx = wc * 0.70710678f / (2.0f * A303_PI);
  f->b0 = (0.00045522346f + 6.1922189f * fx) / (1.0f + 12.358354f * fx + 4.4156345f * (fx * fx));
  float k = fx*(fx*(fx*(fx*(fx*(fx+7198.6997f)-5837.7917f)-476.47308f)+614.95611f)+213.87126f)+16.998792f;
  float g = k * 0.0588235294f;     /* 1/17 */
  g = (g - 1.0f) * r + 1.0f;
  f->g = g * (1.0f + r);
  f->k = k * r;
}
static void a303_teebee_set_res(a303_teebee *f, float resPercent)
{
  float r = 0.01f * resPercent;
  f->resSkewed = (1.0f - expf(-3.0f * r)) / (1.0f - expf(-3.0f));
  a303_teebee_coeffs(f);
}
static inline void A303_RAM a303_teebee_set_cutoff(a303_teebee *f, float fc)
{
  if (fc < 40.0f) fc = 40.0f; else if (fc > 20000.0f) fc = 20000.0f;
  if (fc != f->cutoff) { f->cutoff = fc; a303_teebee_coeffs(f); }
}
#ifndef A303_FB_LIMIT
#define A303_FB_LIMIT 8.0f     /* feedback soft-limit; well above normal levels */
#endif
static inline float A303_RAM a303_softclip(float x)   /* tanh-like, ~linear for |x| << limit */
{
  const float L = A303_FB_LIMIT;
  float u = x * (1.0f / L);
  if (u > 3.0f) return L;
  if (u < -3.0f) return -L;
  return L * u * (27.0f + u * u) / (27.0f + 9.0f * u * u);
}
static inline float A303_RAM a303_teebee_tick(a303_teebee *f, float in)
{
  float fb = a303_onepole_tick(&f->fbHp, f->k * f->y4);
  float y0 = in - a303_softclip(fb);
  f->y1 += 2.0f * f->b0 * (y0 - f->y1 + f->y2);
  f->y2 +=        f->b0 * (f->y1 - 2.0f * f->y2 + f->y3);
  f->y3 +=        f->b0 * (f->y2 - 2.0f * f->y3 + f->y4);
  f->y4 +=        f->b0 * (f->y3 - 2.0f * f->y4);
  return 2.0f * f->g * f->y4;
}

/* ------------------------------------------------------ amp envelope */
typedef struct {
  float fs, inc;                       /* inc = ms per sample */
  float attack, decay, release, sustain;
  float attC, decC, relC;
  float time, out;
  int   noteOn;
} a303_ampenv;

static float a303_coef_ms(float ms, float fs)
{
  return ms > 0.0f ? 1.0f - expf(-1.0f / (fs * 0.001f * ms)) : 1.0f;
}
static void a303_ampenv_set_release(a303_ampenv *e, float ms)
{
  e->release = ms; e->relC = a303_coef_ms(ms, e->fs);
}
static inline float A303_RAM a303_ampenv_tick(a303_ampenv *e)
{
  float o;
  if (e->time <= e->attack) {
    o = e->out + e->attC * (1.0f - e->out); e->time += e->inc;
  } else if (e->time <= e->attack + e->decay) {
    o = e->out + e->decC * (e->sustain - e->out); e->time += e->inc;
  } else if (e->noteOn) {
    o = e->out + e->decC * (e->sustain - e->out);
  } else {
    o = e->out + e->relC * (0.0f - e->out); e->time += e->inc;
  }
  e->out = o;
  return o;
}

/* ------------------------------------------------------------- voice */
typedef struct {
  float fs, fsOs;

  /* user parameters (Open303 units) */
  float tuning;         /* A4 in Hz (440)              */
  float cutoff;         /* Hz, 314..2394 on a 303      */
  float envMod;         /* percent 0..100              */
  float normalDecay;    /* ms, 200..2000               */
  float accent;         /* 0..1                        */
  float ampScaler;      /* linear volume               */
  float blend;          /* 0 = saw, 1 = square         */
  float sub;            /* sub oscillator level 0..1 (square, an octave down; not on a real 303) */
  float pitchBend;      /* frequency factor            */

  /* fixed / internal */
  float accentDecay, normalAmpRelease, accentAmpRelease;
  float envScaler, envOffset, accentGain;

  /* oscillator */
  float phase, inc, oscFreq;
  float subPhase;                      /* sub oscillator: half the main phase rate */
  float slewCoef, slewY;               /* pitch slew limiter (slide) */

  /* modulation */
  float megC, megY, megInit;           /* main (filter) envelope   */
  float rc1C, rc1Y, rc2C, rc2Y;
  a303_ampenv amp;
  a303_biquad declick;

  /* audio path */
  a303_onepole hp1, hp2, allpass;
  a303_biquad  notch;
  a303_teebee  filter;
  a303_aa      aa;

  int idle;
} a303;

static float a303_leaky_coef(float ms, float fs)
{
  return ms > 0.0f ? expf(-1.0f / (fs * 0.001f * ms)) : 0.0f;
}

static void a303_env_mod_calc(a303 *v)
{
  /* measured mapping from Open303::calculateEnvModScalerAndOffset */
  const float c0 = 313.8152786f, c1 = 2394.411987f;
  const float oF = 0.048292931f, oC = 0.294391201f;
  const float sLoF = 3.773996325f, sLoC = 0.736965594f;
  const float sHiF = 4.194548788f, sHiC = 0.864344901f;
  float e = v->envMod * 0.01f;
  float c = logf(v->cutoff / c0) / logf(c1 / c0);
  float sLo = sLoF * e + sLoC, sHi = sHiF * e + sHiC;
  v->envScaler = (1 - c) * sLo + c * sHi;
  v->envOffset = oF * c + oC;
}

static void a303_set_main_env_decay(a303 *v, float ms)
{
  v->megC = expf(-1.0f / (0.001f * ms * v->fs));
  v->megInit = 1.0f / v->megC;
}

static inline void a303_set_cutoff(a303 *v, float hz)      { v->cutoff = hz; a303_env_mod_calc(v); }
static inline void a303_set_env_mod(a303 *v, float pct)    { v->envMod = pct; a303_env_mod_calc(v); }
static inline void a303_set_resonance(a303 *v, float pct)  { a303_teebee_set_res(&v->filter, pct); }
static inline void a303_set_decay(a303 *v, float ms)       { v->normalDecay = ms; }
static inline void a303_set_accent(a303 *v, float pct)     { v->accent = 0.01f * pct; }
static inline void a303_set_volume_db(a303 *v, float db)   { v->ampScaler = powf(10.0f, db / 20.0f); }
static inline void a303_set_waveform(a303 *v, float b)     { v->blend = b; }
static inline void a303_set_sub(a303 *v, float lvl)        { v->sub = lvl; }
static inline void a303_set_tuning(a303 *v, float a4)      { v->tuning = a4; }
static inline void a303_set_slide_time(a303 *v, float ms)  { v->slewCoef = a303_leaky_coef(ms, v->fs); }

static void a303_init(a303 *v, float sampleRate)
{
  memset(v, 0, sizeof(*v));
  v->fs = sampleRate;
  v->fsOs = sampleRate * A303_OS;

  v->tuning = 440.0f;
  v->ampScaler = 1.0f;
  v->oscFreq = 440.0f;
  v->accentDecay = 200.0f;
  v->normalAmpRelease = 1.0f;
  v->accentAmpRelease = 50.0f;
  v->pitchBend = 1.0f;
  v->blend = 0.0f;
  v->idle = 1;

  /* main envelope + RCs */
  a303_set_main_env_decay(v, 1000.0f);
  v->normalDecay = 1000.0f;
  v->rc1C = a303_leaky_coef(0.0f, v->fs);
  v->rc2C = a303_leaky_coef(15.0f, v->fs);
  v->slewCoef = a303_leaky_coef(60.0f, v->fs);

  /* amp envelope: attack 0, decay 1230 ms, sustain 0, release 0.5 ms */
  v->amp.fs = v->fs;
  v->amp.inc = 1000.0f / v->fs;
  v->amp.attack = 0.0f;  v->amp.attC = 1.0f;
  v->amp.decay = 1230.0f; v->amp.decC = a303_coef_ms(1230.0f, v->fs);
  v->amp.sustain = 0.0f;
  a303_ampenv_set_release(&v->amp, 0.5f);
  v->amp.time = 1e9f;

  a303_biquad_lp12(&v->declick, 200.0f, 0.70710678f, v->fs);

  a303_onepole_hp(&v->hp1, 44.486f, v->fsOs);
  a303_onepole_hp(&v->hp2, 24.167f, v->fs);
  a303_onepole_ap(&v->allpass, 14.008f, v->fs);
  a303_biquad_notch(&v->notch, 7.5164f, 4.7f, v->fs);

  v->filter.twoPiOverFs = 2.0f * A303_PI / v->fsOs;
  v->filter.cutoff = 1000.0f;
  a303_onepole_hp(&v->filter.fbHp, 150.0f, v->fsOs);
  a303_teebee_set_res(&v->filter, 0.0f);

  v->cutoff = 1000.0f;
  v->envMod = 25.0f;
  a303_env_mod_calc(v);
}

/* Fast 2^x (rel. error < 1e-4, ~0.15 cent). The SDK's exp2f goes through soft-double maths,
   far too slow to call once per sample on the RP2350. */
static inline float A303_RAM a303_exp2(float x)
{
  if (x < -126.0f) x = -126.0f; else if (x > 126.0f) x = 126.0f;
  int i = (int)x; if ((float)i > x) i--;
  float f = x - (float)i;
  float p = 1.0f + f * (0.69314718f + f * (0.24022650f + f * (0.05550411f
            + f * (0.00961813f + f * 0.00133336f))));
  union { float f; uint32_t u; } b; b.u = (uint32_t)(i + 127) << 23;
  return b.f * p;
}

static inline float a303_note_freq(a303 *v, int note)
{
  return v->tuning * a303_exp2((note - 69) * (1.0f / 12.0f));
}

static void a303_trigger(a303 *v, int note, int accent)
{
  if (v->idle) {
    v->phase = 0.0f;
    v->subPhase = 0.0f;
    memset(&v->filter.y1, 0, 4 * sizeof(float));
    v->filter.fbHp.x1 = v->filter.fbHp.y1 = 0.0f;
    v->hp1.x1 = v->hp1.y1 = v->hp2.x1 = v->hp2.y1 = 0.0f;
    v->allpass.x1 = v->allpass.y1 = 0.0f;
    memset(&v->aa, 0, sizeof(v->aa));
  }
  if (accent) {
    v->accentGain = v->accent;
    a303_set_main_env_decay(v, v->accentDecay);
    a303_ampenv_set_release(&v->amp, v->accentAmpRelease);
  } else {
    v->accentGain = 0.0f;
    a303_set_main_env_decay(v, v->normalDecay);
    a303_ampenv_set_release(&v->amp, v->normalAmpRelease);
  }
  v->oscFreq = a303_note_freq(v, note);
  v->slewY = v->oscFreq;
  v->megY = v->megInit;              /* mainEnv.trigger() */
  v->amp.time = 0.0f;                /* ampEnv.noteOn(startFromCurrentLevel=true) */
  v->amp.noteOn = 1;
  v->idle = 0;
}

static void a303_slide(a303 *v, int note, int accent)
{
  v->oscFreq = a303_note_freq(v, note);
  if (accent) {
    v->accentGain = v->accent;
    a303_set_main_env_decay(v, v->accentDecay);
    a303_ampenv_set_release(&v->amp, v->accentAmpRelease);
  } else {
    v->accentGain = 0.0f;
    a303_set_main_env_decay(v, v->normalDecay);
    a303_ampenv_set_release(&v->amp, v->normalAmpRelease);
  }
  v->idle = 0;
}

static void a303_release(a303 *v)
{
  v->amp.noteOn = 0;
  v->amp.time = v->amp.attack + v->amp.decay + v->amp.inc;
}

/* Bend pitch towards a new frequency without envelopes (MIDI note-stack return). */
static inline void a303_set_pitch(a303 *v, int note) { v->oscFreq = a303_note_freq(v, note); }

static inline float A303_RAM a303_tick(a303 *v)
{
  if (v->idle) return 0.0f;

  /* pitch with slide */
  v->slewY = v->oscFreq + v->slewCoef * (v->slewY - v->oscFreq);
  float freq = v->slewY * v->pitchBend;
  if (freq > 20000.0f) freq = 20000.0f;
  v->inc = (float)A303_TLEN * freq / v->fsOs;

  /* filter cutoff from main envelope + accent sweep */
  v->megY *= v->megC;
  float meg = v->megY;
  v->rc1Y = meg + v->rc1C * (v->rc1Y - meg);
  float t2in = v->accentGain > 0.0f ? meg : 0.0f;
  v->rc2Y = t2in + v->rc2C * (v->rc2Y - t2in);
  float m = v->envScaler * (v->rc1Y - v->envOffset) + v->accentGain * v->rc2Y;
  a303_teebee_set_cutoff(&v->filter, v->cutoff * a303_exp2(m));

  /* VCA */
  float ampOut = a303_ampenv_tick(&v->amp);
  if (v->amp.noteOn) ampOut += 0.45f * meg + v->accentGain * 4.0f * meg;
  ampOut = a303_biquad_tick(&v->declick, ampOut);

  /* mip-map level from the exponent of the phase increment */
  int tbl;
  { union { float f; uint32_t u; } bits; bits.f = v->inc;
    tbl = (int)((bits.u >> 23) & 0xFF) - 127 + 2; }
  if (tbl < 0) tbl = 0; else if (tbl >= A303_NTABLES) tbl = A303_NTABLES - 1;
  const float *t1 = a303_tables[0][tbl], *t2 = a303_tables[1][tbl];
  const float w1 = 1.0f - v->blend, w2 = 0.5f * v->blend;
  /* sub: the square table one mip level down (half the frequency) */
  const float ws = 0.6f * v->sub;
  const float *ts = a303_tables[1][tbl > 0 ? tbl - 1 : 0];
  const float subInc = 0.5f * v->inc;

  float s = 0.0f;
  for (int i = 0; i < A303_OS; i++) {
    while (v->phase >= (float)A303_TLEN) v->phase -= (float)A303_TLEN;
    int   ip = (int)v->phase;
    float fr = v->phase - (float)ip;
    /* the waveform is usually pure saw or pure square: skip the unused table */
    float o = 0.0f;
    if (w1 != 0.0f) o += w1 * (t1[ip] + fr * (t1[ip + 1] - t1[ip]));
    if (w2 != 0.0f) o += w2 * (t2[ip] + fr * (t2[ip + 1] - t2[ip]));
    if (ws != 0.0f) {
      while (v->subPhase >= (float)A303_TLEN) v->subPhase -= (float)A303_TLEN;
      int   is = (int)v->subPhase;
      float fs = v->subPhase - (float)is;
      o += ws * (ts[is] + fs * (ts[is + 1] - ts[is]));
    }
    v->subPhase += subInc;
    v->phase += v->inc;
    s = -o;
    s = a303_onepole_tick(&v->hp1, s);
    s = a303_teebee_tick(&v->filter, s);
    s = a303_aa_tick(&v->aa, s);
  }
  s = a303_onepole_tick(&v->allpass, s);
  s = a303_onepole_tick(&v->hp2, s);
  s = a303_biquad_tick(&v->notch, s);
  return s * ampOut * v->ampScaler;
}

#ifdef __cplusplus
}
#endif
#endif /* ACID303_H */
