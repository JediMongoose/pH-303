// ============================================================================
//  State shared between core 0 (panel, OLED, MIDI, storage) and core 1 (audio)
// ============================================================================
#pragma once
#include <Arduino.h>
#include <atomic>
#include "config.h"

#define NUM_VOICES 2

// ---- Song data ----------------------------------------------------------------
// A song is a name, its sound and 8 parts. A part is 1-8 bars of 16 steps for
// voice A and voice B, and loops until another part is picked. bars = 0: an
// empty part (its key does nothing).
// A step: NOTE plays its note, TIE holds the note before it, REST is silent.
// ACCENT as on the 303; SLIDE glides from this note into the next.
enum : uint8_t { ST_REST = 0, ST_NOTE = 1, ST_TIE = 2, ST_KIND = 3, SF_ACCENT = 4, SF_SLIDE = 8 };
struct Step { uint8_t note, flags; };

// ---- Sound parameters, all 0..1 ---------------------------------------------
enum Param : uint8_t {
  // per voice
  P_CUTOFF = 0, P_RESO, P_ENVMOD, P_DECAY, P_ACCENT, P_WAVE, P_TUNING,
  P_DRIVE,                                      // distortion: 0 = clean
  P_DSEND,                                      // delay send
  P_SUB,                                        // sub oscillator level
  NUM_VPARAMS,
  // global
  P_TEMPO = NUM_VPARAMS, P_VOLUME, P_MIX,       // P_MIX: 0 = A only, .5 = both, 1 = B only
  P_DTIME,                                      // delay time: 6 steps synced to the tempo
  P_DFB,                                        // delay feedback
  P_REVERB,                                     // reverb level (both voices)
  NUM_PARAMS
};
#define NUM_GPARAMS (NUM_PARAMS - NUM_VPARAMS)
// saved per song: every voice parameter, and these globals (VOLUME and MIX are the player's)
inline bool songParam(int p) { return p < NUM_VPARAMS || (p != P_VOLUME && p != P_MIX); }

#define SONG_VP 16                              // room for new voice parameters in the file
#define SONG_GP 8
static_assert(NUM_VPARAMS <= SONG_VP && NUM_GPARAMS <= SONG_GP, "song file: raise SONG_VP / SONG_GP");

struct SongData {
  uint32_t magic;
  uint16_t version;
  uint16_t size;
  char     name[NAME_LEN + 1];
  uint8_t  bars[NUM_PARTS];                     // 0 = empty part
  uint8_t  pad[3];
  float    vp[NUM_VOICES][SONG_VP];
  float    gp[SONG_GP];
  Step     steps[NUM_PARTS][MAX_BARS][NUM_VOICES][NUM_STEPS];
  uint32_t checksum;
};
#define SONG_MAGIC   0x33304870u                // "pH03"
#define SONG_VERSION 1

// Songs in memory: the one playing, one queued, and room for edited songs that
// haven't been saved yet (saves only happen while stopped).
#define NUM_BUFS 4

enum ClockMode : uint8_t { CLOCK_AUTO = 0, CLOCK_INTERNAL = 1 };

struct Shared {
  SongData songs[NUM_BUFS];
  volatile float   vparams[NUM_VOICES][NUM_VPARAMS];   // the live sound
  volatile float   gparams[NUM_GPARAMS];
  volatile uint8_t curBuf;                      // song playing (buffer)
  volatile int8_t  queuedBuf;                   // -1 = none; starts when the playing part's loop ends
  volatile uint8_t curPart;                     // part playing (or picked, when stopped)
  volatile int8_t  pendingPart;                 // -1 = none; starts when the playing part's loop ends
  volatile uint8_t editVoice;                   // voice the panel controls (A/B key)
  volatile uint8_t clockMode;

  // engine -> panel (written by core 1)
  volatile bool     playing;
  volatile bool     extClock;                   // following MIDI clock
  volatile float    extBpm;                     // its tempo
  volatile int8_t   playStep;                   // -1 when stopped
  volatile int8_t   playBar;
  volatile uint32_t tickCount;                  // 24 ppqn ticks since start
  volatile int8_t   transpose;                  // semitones (MIDI keyboard transpose)
  volatile uint32_t swapCount;                  // +1 each time a queued song starts
  volatile uint8_t  soundEdited[NUM_BUFS];      // set at a swap: that song's sound had been changed
  volatile uint32_t cpuMaxUs, cpuAvgUs;
  volatile uint32_t underruns;
  volatile bool     muteReq, muted;             // flash writes: core 0 asks, core 1 confirms silence
  volatile uint16_t outPeak;
};
extern Shared g;

inline SongData &curSong() { return g.songs[g.curBuf]; }
inline int partBars(const SongData &s, int part) { return s.bars[part] < 1 ? 1 : s.bars[part]; }

// parameter p of voice v (global parameters ignore v)
inline volatile float &param(int v, int p) {
  return p < NUM_VPARAMS ? g.vparams[v][p] : g.gparams[p - NUM_VPARAMS];
}

// live sound <-> a song's stored sound
inline void soundToSong(SongData &s) {
  for (int v = 0; v < NUM_VOICES; v++) for (int i = 0; i < NUM_VPARAMS; i++) s.vp[v][i] = g.vparams[v][i];
  for (int i = 0; i < NUM_GPARAMS; i++) if (songParam(NUM_VPARAMS + i)) s.gp[i] = g.gparams[i];
}
inline void songToSound(const SongData &s) {
  for (int v = 0; v < NUM_VOICES; v++) for (int i = 0; i < NUM_VPARAMS; i++) g.vparams[v][i] = s.vp[v][i];
  for (int i = 0; i < NUM_GPARAMS; i++) if (songParam(NUM_VPARAMS + i)) g.gparams[i] = s.gp[i];
}
// true if the live sound differs from the song's stored one (beyond knob noise)
inline bool soundDiffers(const SongData &s) {
  for (int v = 0; v < NUM_VOICES; v++)
    for (int i = 0; i < NUM_VPARAMS; i++) if (fabsf(s.vp[v][i] - g.vparams[v][i]) > 0.012f) return true;
  for (int i = 0; i < NUM_GPARAMS; i++)
    if (songParam(NUM_VPARAMS + i) && fabsf(s.gp[i] - g.gparams[i]) > 0.002f) return true;   // tempo: 1 BPM = 0.007
  return false;
}

// delay time in 16th notes: 1/16, 1/8 triplet, 1/8, dotted 1/8, 1/4, dotted 1/4
static const float DELAY_SIXTEENTHS[6] = { 1.0f, 4.0f / 3.0f, 2.0f, 3.0f, 4.0f, 6.0f };
static const char *const DELAY_NAMES[6] = { "1/16", "1/8T", "1/8", "1/8.", "1/4", "1/4." };
inline int delayDivision(float p) { int i = (int)(p * 6.0f); return i < 0 ? 0 : (i > 5 ? 5 : i); }

// raw pot reading (0..1) -> knob position (0..1), undoing an A (log) taper
inline float potLinear(float r) {
#if POT_TAPER_A
  return r < POT_A_MID ? 0.5f * r / POT_A_MID
                       : 0.5f + 0.5f * (r - POT_A_MID) / (1.0f - POT_A_MID);
#else
  return r;
#endif
}

inline float paramToBpm(float p) { return 60.0f + p * 140.0f; }          // 60..200
inline float bpmToParam(float bpm) {
  float p = (bpm - 60.0f) / 140.0f;
  return p < 0 ? 0 : (p > 1 ? 1 : p);
}

// ---- Event queue core 0 -> core 1 (single producer / single consumer) -----
enum EvType : uint8_t {
  EV_PLAY_TOGGLE = 1,
  EV_STOP,
  EV_MIDI_START, EV_MIDI_CONTINUE, EV_MIDI_STOP, EV_MIDI_CLOCK,
  EV_NOTE_ON,       // a = note, b = velocity, c = voice
  EV_NOTE_OFF,      // a = note, c = voice
  EV_ALL_NOTES_OFF,
  EV_PITCH_BEND,    // a = lsb, b = msb, c = voice
};

struct Event { uint8_t type, a, b, c; };

class EventQueue {
public:
  bool push(uint8_t type, uint8_t a = 0, uint8_t b = 0, uint8_t c = 0) {
    uint32_t h = head_.load(std::memory_order_relaxed);
    uint32_t n = (h + 1) & (SIZE - 1);
    if (n == tail_.load(std::memory_order_acquire)) return false;   // full
    buf_[h] = Event{ type, a, b, c };
    head_.store(n, std::memory_order_release);
    return true;
  }
  bool pop(Event &e) {
    uint32_t t = tail_.load(std::memory_order_relaxed);
    if (t == head_.load(std::memory_order_acquire)) return false;    // empty
    e = buf_[t];
    tail_.store((t + 1) & (SIZE - 1), std::memory_order_release);
    return true;
  }
private:
  static const uint32_t SIZE = 256;
  Event buf_[SIZE];
  std::atomic<uint32_t> head_{0}, tail_{0};
};
extern EventQueue events;

// ---- module entry points ---------------------------------------------------
void engineSetup();          // core 1
void engineLoop();           // core 1
void audioMute(bool on);     // core 0: fade the output to silence (and wait) before a flash write
void uiSetup();              // core 0
void uiLoop();
void uiParamChangedExternally(int p);   // MIDI CC moved a value: the pots pick it up again
void midiSetup();
void midiPoll();
bool midiActivity();         // true briefly after any MIDI byte

// storage.cpp
void storageSetup(bool factory);         // mounts the file system, makes the factory songs if needed
int  storageSongCount();                 // songs that exist
int  storageSongAt(int i);               // i-th existing song's number (0..NUM_SONGS-1)
int  storageIndexOf(int num);            // position of song num in the list, -1 = none
const char *storageSongName(int num);
bool storageLoadSong(int num, SongData &s);
extern int8_t bufSong[NUM_BUFS];         // song number in each buffer, -1 = free
extern bool   bufDirty[NUM_BUFS];        // edited since loaded / saved
int  storageFreeBuf();                   // a buffer that is free to load into, -1 = none
void storageMarkDirty(int buf);
void storagePoll();                      // core 0 loop: saves edited songs while stopped
bool storageSaveAll();
void songClear(SongData &s, const char *name);
// for the web page (web.cpp)
uint32_t storageGeneration();            // bumped on every edit
uint32_t storageListGeneration();        // bumped when the song list changes
bool storageOk();
bool storageFsUsage(uint32_t &used, uint32_t &total);
bool storageExists(int num);
int  storageBufOf(int num);              // buffer holding song num, -1 = none
int  storageFreeSlot();                  // first unused song number, -1 = full
bool storageAnyDirty();
const char *storageShownName(int num);
bool storageSnapshot(int num, SongData &s);
bool storageWrite(int num, SongData &s); // flash write: only while stopped
bool storageDelete(int num);             // (stopped) not the playing or queued song
bool storageValid(SongData &s);
uint32_t storageChecksumOf(const SongData &s);
bool storageRestoreBegin();
bool storageRestoreAdd(int num, SongData &s);
void storageRestoreAbort();
void storageRestoreCommit();
void storageFactory(SongData &tmp);
// ui.cpp, for the web page
void uiSelectPart(int part);             // as a white key
void uiLoadSong(int num);                // as the song list + ENTER (queued while playing)
void uiSetVoice(int v);                  // as the A/B key
void uiMessage(const char *a, const char *b = "");
void uiReloadCurrent();                  // (stopped) after a restore: load the playing song from flash again
// web.cpp
void webSetup();
void webLoop();
void webPrintStatus();
struct WebInfo {                         // for the OLED's Wi-Fi screen (FUNC + ENTER)
  uint8_t mode;                          // 0 Wi-Fi off, 1 own network, 2 joining, 3 on a network
  char ssid[33];                         // the network (own or joined)
  char pass[24];                         // own network only
  char host[24];                         // ph303.local
  char ip[16];
};
void webInfo(WebInfo &w);
