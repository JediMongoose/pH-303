// ============================================================================
//  Songs on flash (LittleFS): one file per song, /songs/NNN.bin
//
//  Needs the 2 MB file system in the build: FQBN option flash=4194304_2097152
//  (Tools > Flash Size > "4MB (Sketch: 2MB, FS: 2MB)"). Without it the
//  machine still plays the factory songs but forgets every change.
//
//  Saving writes flash, which pauses the audio core, so it only happens while
//  stopped: 2 s after the last edit and at least 1 s after RUN/STOP.
//  The first start (no songs on flash) writes the 8 factory songs.
// ============================================================================
#include <Arduino.h>
#include <LittleFS.h>
#include "shared.h"

static bool     fsOk = false;
static bool     exists[NUM_SONGS];
static char     names[NUM_SONGS][NAME_LEN + 1];
static uint8_t  order[NUM_SONGS];          // existing songs, by number
static int      count = 0;

int8_t bufSong[NUM_BUFS];
bool   bufDirty[NUM_BUFS];
static uint32_t dirtyAt = 0, playingAt = 0;
static uint32_t gen = 0, listGen = 0;             // bumped on every edit / every change to the song list
uint32_t storageGeneration() { return gen; }
uint32_t storageListGeneration() { return listGen; }

static void fileName(char *b, int num) { snprintf(b, 24, "/songs/%03d.bin", num + 1); }

static uint32_t checksum(const SongData &s) {
  const uint8_t *p = (const uint8_t *)&s;
  uint32_t h = 2166136261u;                        // FNV-1a
  for (size_t i = 0; i < offsetof(SongData, checksum); i++) { h ^= p[i]; h *= 16777619u; }
  return h;
}

static void rebuildOrder() {
  listGen++;
  count = 0;
  for (int i = 0; i < NUM_SONGS; i++) if (exists[i]) order[count++] = i;
}

int storageSongCount() { return count; }
int storageSongAt(int i) { return (i >= 0 && i < count) ? order[i] : -1; }
int storageIndexOf(int num) { for (int i = 0; i < count; i++) if (order[i] == num) return i; return -1; }
const char *storageSongName(int num) { return (num >= 0 && num < NUM_SONGS) ? names[num] : ""; }

// a loaded song is checked and tidied, so nothing in it can upset the engine
static void sanitize(SongData &s) {
  s.name[NAME_LEN] = 0;
  for (int p = 0; p < NUM_PARTS; p++) if (s.bars[p] > MAX_BARS) s.bars[p] = MAX_BARS;
  for (int v = 0; v < NUM_VOICES; v++) for (int i = 0; i < SONG_VP; i++) s.vp[v][i] = constrain(s.vp[v][i], 0.0f, 1.0f);
  for (int i = 0; i < SONG_GP; i++) s.gp[i] = constrain(s.gp[i], 0.0f, 1.0f);
  for (auto &part : s.steps) for (auto &bar : part) for (auto &voice : bar) for (Step &st : voice) {
    if (st.note > 127) st.note = 127;
    if ((st.flags & ST_KIND) == 3) st.flags = ST_REST;
  }
}

bool storageLoadSong(int num, SongData &s) {
  if (!fsOk || num < 0 || num >= NUM_SONGS) return false;
  char fn[24]; fileName(fn, num);
  File f = LittleFS.open(fn, "r");
  if (!f) return false;
  size_t n = f.read((uint8_t *)&s, sizeof(s));
  f.close();
  if (n != sizeof(s) || s.magic != SONG_MAGIC || s.version != SONG_VERSION || s.checksum != checksum(s)) {
    Serial.printf("storage: song %d is damaged or from another version\n", num + 1);
    return false;
  }
  sanitize(s);
  return true;
}

// write song s as number num (audio is muted around it: flash writes pause core 1)
static bool writeSong(int num, SongData &s) {
  if (!fsOk) return false;
  s.magic = SONG_MAGIC; s.version = SONG_VERSION; s.size = sizeof(SongData);
  s.checksum = checksum(s);
  char fn[24], tmp[24]; fileName(fn, num); snprintf(tmp, sizeof tmp, "/songs/tmp.bin");
  File f = LittleFS.open(tmp, "w");               // write a copy, then swap: a power cut
  if (!f) return false;                            // mid-save keeps the old file
  size_t n = f.write((const uint8_t *)&s, sizeof(s));
  f.close();
  if (n != sizeof(s)) return false;
  LittleFS.remove(fn);
  if (!LittleFS.rename(tmp, fn)) return false;
  exists[num] = true;
  memcpy(names[num], s.name, NAME_LEN + 1);
  rebuildOrder();
  return true;
}

int storageFreeBuf() {
  for (int b = 0; b < NUM_BUFS; b++)
    if (b != g.curBuf && b != g.queuedBuf && !bufDirty[b]) return b;
  return -1;
}

void storageMarkDirty(int buf) {
  if (buf < 0 || buf >= NUM_BUFS || bufSong[buf] < 0) return;
  bufDirty[buf] = true;
  dirtyAt = millis();
  gen++;
}

bool storageSaveAll() {
  bool any = false;
  for (int b = 0; b < NUM_BUFS; b++) if (bufDirty[b] && bufSong[b] >= 0) any = true;
  if (!any || !fsOk) return false;
  uint32_t t0 = millis();
  bool ok = true;
  audioMute(true);
  for (int b = 0; b < NUM_BUFS; b++) {
    if (!bufDirty[b] || bufSong[b] < 0) continue;
    if (b == g.curBuf) soundToSong(g.songs[b]);   // the live sound belongs to the song playing
    if (writeSong(bufSong[b], g.songs[b])) bufDirty[b] = false;
    else ok = false;
  }
  audioMute(false);
  Serial.printf("storage: %s (%lu ms)\n", ok ? "saved" : "SAVE FAILED", (unsigned long)(millis() - t0));
  return ok;
}

void storagePoll() {
  uint32_t now = millis();
  static uint32_t lastCheck = 0;
  for (int b = 0; b < NUM_BUFS; b++)                // the engine noticed a changed sound at a song change
    if (g.soundEdited[b]) { g.soundEdited[b] = 0; storageMarkDirty(b); }
  if (now - lastCheck > 500) {                      // knob moves: compare with the song's stored sound
    lastCheck = now;
    if (!bufDirty[g.curBuf] && soundDiffers(curSong())) storageMarkDirty(g.curBuf);
  }
  if (g.playing) { playingAt = now; return; }
  bool any = false;
  for (int b = 0; b < NUM_BUFS; b++) any |= bufDirty[b];
  if (any && now - dirtyAt > 2000 && now - playingAt > 1000) storageSaveAll();
}

// ---------------------------------------------------------------- for the web page
// (all on core 0; the ones that write flash are only called while stopped)
bool storageOk() { return fsOk; }
bool storageFsUsage(uint32_t &used, uint32_t &total) {   // the file system's bytes (OLED system page)
  FSInfo i;
  if (!fsOk || !LittleFS.info(i)) return false;
  used = i.usedBytes; total = i.totalBytes;
  return true;
}
bool storageExists(int num) { return num >= 0 && num < NUM_SONGS && exists[num]; }
int  storageBufOf(int num) { if (num < 0) return -1; for (int b = 0; b < NUM_BUFS; b++) if (bufSong[b] == num) return b; return -1; }
int  storageFreeSlot() { for (int i = 0; i < NUM_SONGS; i++) if (!exists[i]) return i; return -1; }
bool storageAnyDirty() { for (int b = 0; b < NUM_BUFS; b++) if (bufDirty[b]) return true; return false; }

// the name to show: an edited (not yet saved) name in a buffer wins
const char *storageShownName(int num) {
  int b = storageBufOf(num);
  return b >= 0 ? g.songs[b].name : storageSongName(num);
}

// song num as it is now (its buffer, with the live sound if it is playing, else its file)
bool storageSnapshot(int num, SongData &s) {
  int b = storageBufOf(num);
  if (b < 0) return storageLoadSong(num, s);
  memcpy(&s, &g.songs[b], sizeof(SongData));
  if (b == g.curBuf) soundToSong(s);
  return true;
}

// buffers (other than the playing one and the queued one) that hold song num are let go
static void dropBuffers(int num) {
  for (int b = 0; b < NUM_BUFS; b++)
    if (bufSong[b] == num && b != g.curBuf && b != g.queuedBuf) { bufSong[b] = -1; bufDirty[b] = false; }
}

// write s as song num (a new song, or one not in a buffer)
bool storageWrite(int num, SongData &s) {
  if (num < 0 || num >= NUM_SONGS) return false;
  dropBuffers(num);
  audioMute(true);
  bool ok = writeSong(num, s);
  audioMute(false);
  return ok;
}

bool storageDelete(int num) {
  if (!fsOk || !storageExists(num) || bufSong[g.curBuf] == num || (g.queuedBuf >= 0 && bufSong[g.queuedBuf] == num)) return false;
  dropBuffers(num);
  char fn[24]; fileName(fn, num);
  audioMute(true);
  bool ok = LittleFS.remove(fn);
  audioMute(false);
  exists[num] = false; names[num][0] = 0;
  rebuildOrder();
  return ok;
}

uint32_t storageChecksumOf(const SongData &s) { return checksum(s); }

// a song from a backup: checked like a loaded one
bool storageValid(SongData &s) {
  if (s.magic != SONG_MAGIC || s.version != SONG_VERSION || s.size != sizeof(SongData) || s.checksum != checksum(s)) return false;
  sanitize(s);
  return true;
}

// restore: the backup's songs go to /restore first; only when all of them are in
// does it replace /songs (a bad or cut-off upload changes nothing)
static void clearDir(const char *dir) {
  char fn[48];
  for (;;) {                                      // remove one at a time: no deleting under an open listing
    Dir d = LittleFS.openDir(dir);
    if (!d.next()) break;
    snprintf(fn, sizeof fn, "%s/%s", dir, d.fileName().c_str());
    if (!LittleFS.remove(fn)) break;
  }
}
bool storageRestoreBegin() {
  if (!fsOk) return false;
  audioMute(true);
  LittleFS.mkdir("/restore");
  clearDir("/restore");
  audioMute(false);
  return true;
}
bool storageRestoreAdd(int num, SongData &s) {
  if (num < 0 || num >= NUM_SONGS) return false;
  char fn[24]; snprintf(fn, sizeof fn, "/restore/%03d.bin", num + 1);
  s.checksum = checksum(s);                       // sanitize() may have tidied it
  audioMute(true);
  File f = LittleFS.open(fn, "w");
  size_t n = f ? f.write((const uint8_t *)&s, sizeof(s)) : 0;
  if (f) f.close();
  audioMute(false);
  return n == sizeof(s);
}
void storageRestoreAbort() {
  audioMute(true); clearDir("/restore"); LittleFS.rmdir("/restore"); audioMute(false);
}
// (stopped) every song is replaced by the restored ones; the caller reloads the playing song
void storageRestoreCommit() {
  audioMute(true);
  clearDir("/songs");
  for (int i = 0; i < NUM_SONGS; i++) { exists[i] = false; names[i][0] = 0; }
  char from[48], to[24];
  for (;;) {
    Dir d = LittleFS.openDir("/restore");
    if (!d.next()) break;
    String nm = d.fileName();
    int num = atoi(nm.c_str()) - 1;
    snprintf(from, sizeof from, "/restore/%s", nm.c_str());
    if (num >= 0 && num < NUM_SONGS) { fileName(to, num); if (LittleFS.rename(from, to)) { exists[num] = true; continue; } }
    LittleFS.remove(from);
  }
  LittleFS.rmdir("/restore");
  for (int i = 0; i < NUM_SONGS; i++) if (exists[i]) {    // the names, from the files
    char fn[24]; fileName(fn, i);
    File f = LittleFS.open(fn, "r");
    if (f) { f.seek(offsetof(SongData, name)); f.read((uint8_t *)names[i], NAME_LEN); f.close(); }
    names[i][NAME_LEN] = 0;
  }
  audioMute(false);
  for (int b = 0; b < NUM_BUFS; b++) { if (b != g.curBuf) bufSong[b] = -1; bufDirty[b] = false; }
  g.queuedBuf = -1;
  rebuildOrder();
  gen++;
}

// (stopped) the factory songs 1-8 again (tmp: a scratch song); the caller reloads the playing song
static void factorySong(int n, SongData &s);
void storageFactory(SongData &tmp) {
  for (int b = 0; b < NUM_BUFS; b++)
    if (b != g.curBuf && bufSong[b] >= 0 && bufSong[b] < 8) { bufSong[b] = -1; bufDirty[b] = false; }
  g.queuedBuf = -1;
  for (int n = 0; n < 8; n++) { factorySong(n, tmp); storageWrite(n, tmp); }
  if (bufSong[g.curBuf] >= 0 && bufSong[g.curBuf] < 8) bufDirty[g.curBuf] = false;
  gen++;
}

// ---------------------------------------------------------------- empty song
void songClear(SongData &s, const char *name) {
  memset(&s, 0, sizeof(s));
  strncpy(s.name, name, NAME_LEN);
  for (auto &part : s.steps) for (auto &bar : part) for (auto &voice : bar)
    for (Step &st : voice) { st.note = DEFAULT_NOTE; st.flags = ST_REST; }
  for (int v = 0; v < NUM_VOICES; v++) {
    float *p = s.vp[v];
    p[P_CUTOFF] = 0.35f; p[P_RESO] = 0.6f; p[P_ENVMOD] = 0.5f; p[P_DECAY] = 0.3f; p[P_ACCENT] = 0.6f;
    p[P_WAVE] = v ? 1.0f : 0.0f; p[P_TUNING] = 0.5f;
  }
  s.gp[P_TEMPO - NUM_VPARAMS]  = bpmToParam(125);
  s.gp[P_DTIME - NUM_VPARAMS]  = (3 + 0.5f) / 6.0f;   // dotted 1/8
  s.gp[P_DFB - NUM_VPARAMS]    = 0.45f;
}

// ---------------------------------------------------------------- factory songs
// Eight songs, one per style, each in its own key. Part n is energy level n:
// part 1 already grooves (about half the full line's notes, with some of its
// accents, slides and octave jumps), part 8 is full on. The full-on line is
// made first; the lower levels keep fewer of its notes (beats first, then
// off-beats) and fewer of its accents, slides and octave jumps. Each part
// loops 4 bars: 3 bars of its level and a bar of the next, leaning into the
// next part; part 8's last bar is a peak fill. Voice B (a second bass line in
// A's gaps) plays in every part, busier part by part.
// Deterministic: the same every time.
struct VSound { float cut, res, env, dec, acc, wave, drive, send, sub; };
struct Style {
  const char *name;
  int8_t  root;                  // MIDI note (C1 = 24, C2 = 36)
  int8_t  scale[8]; uint8_t nsc; // semitones above the root
  uint8_t density;               // % of steps with a note in the full-on line
  uint8_t acc, slide, up;        // % per note in the full-on line
  float   bpm; VSound a, b; int div; float fb, rev;
};
static const Style STYLES[8] = {
  { "HYPNOTIC", 31, { 0, 2, 3, 5, 7, 8, 10 }, 7, 85, 35, 25, 25,
    132, { .30f, .78f, .58f, .32f, .70f, 0, .15f, .12f, .00f }, { .38f, .66f, .45f, .40f, .60f, 1, .00f, .20f, .00f }, 3, .45f, .15f },
  { "CLASSIC",  36, { 0, 3, 5, 7, 10 },       5, 80, 35, 30, 20,
    126, { .32f, .70f, .55f, .30f, .65f, 0, .00f, .10f, .20f }, { .40f, .60f, .45f, .40f, .60f, 1, .00f, .20f, .00f }, 3, .40f, .10f },
  { "SQUELCH",  38, { 0, 2, 3, 5, 7, 8, 10 }, 7, 90, 40, 20, 15,
    134, { .22f, .88f, .70f, .25f, .80f, 0, .35f, .00f, .00f }, { .30f, .75f, .55f, .35f, .65f, 1, .15f, .15f, .00f }, 2, .35f, .00f },
  { "ROLLING",  33, { 0, 2, 3, 5, 7, 9, 10 }, 7, 75, 25, 40, 15,
    124, { .35f, .72f, .50f, .50f, .55f, 0, .00f, .20f, .30f }, { .30f, .70f, .50f, .50f, .55f, 1, .00f, .25f, .00f }, 1, .50f, .15f },
  { "TECHNO",   29, { 0, 1, 3, 7, 10 },       5, 95, 45, 12, 25,
    136, { .26f, .80f, .62f, .22f, .80f, 0, .45f, .12f, .25f }, { .32f, .70f, .50f, .30f, .65f, 1, .25f, .20f, .00f }, 3, .40f, .12f },
  { "DARK",     28, { 0, 1, 3, 5, 7, 8, 10 }, 7, 85, 35, 20, 20,
    130, { .20f, .85f, .62f, .35f, .75f, 0, .55f, .10f, .25f }, { .25f, .75f, .55f, .40f, .65f, 1, .40f, .20f, .00f }, 4, .40f, .20f },
  { "RAVE",     34, { 0, 3, 5, 6, 7, 10 },    6, 90, 45, 25, 30,
    138, { .30f, .85f, .70f, .25f, .85f, 0, .70f, .15f, .20f }, { .35f, .75f, .55f, .30f, .75f, 1, .50f, .20f, .00f }, 2, .45f, .10f },
  { "TRIBAL",   35, { 0, 3, 5, 7, 10 },       5, 80, 40, 25, 20,
    128, { .28f, .80f, .60f, .30f, .70f, 1, .20f, .15f, .15f }, { .36f, .70f, .50f, .35f, .60f, 0, .00f, .25f, .00f }, 3, .50f, .15f },
};

static uint32_t rs;
static int rnd(int n) { rs = rs * 1664525u + 1013904223u; return (int)((rs >> 16) % (uint32_t)n); }
static bool chance(int pct) { return rnd(100) < pct; }

// a line as steps: note (or -1 = rest, -2 = tie), flags
struct Line { int8_t note[NUM_STEPS]; uint8_t flags[NUM_STEPS]; };
static void toSteps(Step *out, const Line &l) {
  int last = DEFAULT_NOTE;
  for (int i = 0; i < NUM_STEPS; i++) {
    if (l.note[i] == -1)      { out[i].note = last; out[i].flags = ST_REST; }
    else if (l.note[i] == -2) { out[i].note = last; out[i].flags = ST_TIE; }
    else {
      last = l.note[i];
      out[i].note = last;
      out[i].flags = ST_NOTE | (l.flags[i] & 1 ? SF_ACCENT : 0) | (l.flags[i] & 2 ? SF_SLIDE : 0);
    }
  }
}

// step order for thinning: beats, then 8ths, then 16ths (shuffled a little per style)
static void stepOrder(uint8_t o[NUM_STEPS]) {
  static const uint8_t BASE[NUM_STEPS] = { 0, 8, 4, 12, 2, 10, 6, 14, 3, 11, 7, 15, 1, 9, 5, 13 };
  memcpy(o, BASE, NUM_STEPS);
  for (int k = 0; k < 3; k++) {                    // swap within the 8ths and within the 16ths
    int a = 4 + rnd(4), b = 4 + rnd(4); uint8_t t = o[a]; o[a] = o[b]; o[b] = t;
    a = 8 + rnd(8); b = 8 + rnd(8); t = o[a]; o[a] = o[b]; o[b] = t;
  }
}

static int degree(const Style &st, bool low) {     // a scale note above the root, mostly low degrees
  int i = low ? rnd((st.nsc + 1) / 2) : rnd(st.nsc);
  return st.scale[i];
}

// the full-on line for voice A: an 8-step motif, repeated with changes
// (line flags here: 1 = accent, 2 = slide)
static void fullA(Line &l, const Style &st) {
  for (int i = 0; i < 8; i++) {
    bool on = i == 0 || chance(st.density);
    if (!on) { l.note[i] = -1; l.flags[i] = 0; continue; }
    int n = chance(50) ? 0 : degree(st, chance(60));
    if (i != 0 && n + 12 <= 15 && chance(st.up)) n += 12;   // octave jump (stays within root + 15)
    l.note[i] = st.root + n;
    l.flags[i] = (chance(st.acc) ? 1 : 0) | (chance(st.slide) ? 2 : 0);
  }
  for (int i = 8; i < NUM_STEPS; i++) {
    l.note[i] = l.note[i - 8]; l.flags[i] = l.flags[i - 8];
    if (l.note[i] >= 0 && i != 8 && chance(30)) {  // second half: change a few notes
      int n = chance(40) ? 0 : degree(st, false);
      if (n + 12 <= 15 && chance(st.up)) n += 12;
      l.note[i] = st.root + n;
    }
  }
  // drive into the next bar: the last two steps climb
  l.note[14] = st.root + st.scale[st.nsc - 1]; l.flags[14] = 2;
  l.note[15] = st.root + 12;                   l.flags[15] = 1;
}

// the full-on line for voice B: a second bass line with its own syncopated
// rhythm and held notes; root, fifth, octave, seventh
static void fullB(Line &l, const Style &st) {
  static const uint16_t RHYTHM[5] = { 0x4444 | 0x0001, 0x4949, 0x1249 | 0x8000, 0x2524, 0x4A49 };
  static const int8_t B_NOTES[4] = { 0, 7, 12, 10 };
  uint16_t rh = RHYTHM[rnd(5)];
  for (int i = 0; i < NUM_STEPS; i++) {
    if (rh & (1 << i)) {
      int n = B_NOTES[chance(70) ? rnd(2) : 2 + rnd(2)];
      if (n == 10 && st.scale[st.nsc - 1] != 10) n = 7;
      l.note[i] = st.root + n;
      l.flags[i] = (chance(st.acc / 2) ? 1 : 0) | (chance(st.slide) ? 2 : 0);
    } else if (i > 0 && l.note[i - 1] != -1 && chance(55)) {
      l.note[i] = -2; l.flags[i] = 0;               // held: B is the longer, rounder line
    } else { l.note[i] = -1; l.flags[i] = 0; }
  }
}

// energy level e (0..7) of a full line: from keep0 of its notes (in step
// order) at level 0 up to all of them at level 7. With fill, a sparse line
// gets ghost notes in its rests so that level e has at least keep0 + e notes
// (every part busier than the one before)
static void level(Line &out, const Line &full, const uint8_t ord[NUM_STEPS], const Style &st,
                  int e, int keep0, bool fill, const uint8_t rAcc[], const uint8_t rSlide[], const uint8_t rUp[]) {
  int total = 0;
  for (int s = 0; s < NUM_STEPS; s++) if (full.note[s] >= 0) total++;
  if (keep0 > total) keep0 = total;
  int keep = keep0 + ((total - keep0) * e + 3) / 7;
  int pct = 50 + 50 * e / 7;                                   // accents, slides, octave jumps kept (%)
  bool kept[NUM_STEPS] = {};
  int n = 0;
  for (int k = 0; k < NUM_STEPS && n < keep; k++) {
    int s = ord[k];
    if (full.note[s] >= 0) { kept[s] = true; n++; }
  }
  bool ghost[NUM_STEPS] = {};
  for (int k = 0; fill && k < NUM_STEPS && n < keep0 + e; k++) {
    int s = ord[k];
    if (full.note[s] == -1) { ghost[s] = true; n++; }
  }
  int8_t prev = -1;
  for (int s = 0; s < NUM_STEPS; s++) {
    if (kept[s]) {
      int note = full.note[s];
      if (note >= st.root + 12 && rUp[s] >= pct) note -= 12;  // octave jumps: more of them part by part
      uint8_t f = 0;
      if ((full.flags[s] & 1) && rAcc[s] < pct) f |= 1;
      if ((full.flags[s] & 2) && rSlide[s] < pct) f |= 2;
      out.note[s] = note; out.flags[s] = f; prev = s;
    } else if (ghost[s]) {                                   // root on the 8ths, up high on the 16ths
      out.note[s] = st.root + (s % 4 == 3 ? st.scale[st.nsc - 1] : s & 1 ? 12 : 0);
      out.flags[s] = 0; prev = s;
    } else if (full.note[s] == -2 && prev >= 0) {           // the full line's ties stay
      out.note[s] = -2; out.flags[s] = 0;
    } else { out.note[s] = -1; out.flags[s] = 0; prev = -1; }
  }
}

static void factorySong(int n, SongData &s) {
  const Style &st = STYLES[n];
  songClear(s, st.name);
  rs = 0xACED0000u + n * 7919u;
  Line fa, fb;
  fullA(fa, st);
  fullB(fb, st);
  uint8_t orderA[NUM_STEPS], orderB[NUM_STEPS], rAcc[NUM_STEPS], rSlide[NUM_STEPS], rUp[NUM_STEPS];
  stepOrder(orderA);
  stepOrder(orderB);
  for (int i = 0; i < NUM_STEPS; i++) { rAcc[i] = rnd(100); rSlide[i] = rnd(100); }
  for (int i = 0; i < NUM_STEPS; i++) rUp[i] = rnd(100);
  Line la[8], lb[8];
  for (int e = 0; e < 8; e++) {
    level(la[e], fa, orderA, st, e, 8, true, rAcc, rSlide, rUp);    // A: from 8 notes a bar
    level(lb[e], fb, orderB, st, e, 3, false, rAcc, rSlide, rUp);    // B: from 3
  }
  // part 8's last bar: the peak, the full line with its gaps filled an octave up
  Line peak = fa;
  for (int i = 1; i < NUM_STEPS; i += 2)
    if (peak.note[i] == -1) { peak.note[i] = st.root + 12 + (i % 4 == 3 ? st.scale[st.nsc - 1] - 12 : 0); peak.flags[i] = i % 4 == 1 ? 1 : 0; }
  for (int p = 0; p < NUM_PARTS; p++) {
    s.bars[p] = 4;
    for (int b = 0; b < 4; b++) {
      const Line &a = b < 3 ? la[p] : p < NUM_PARTS - 1 ? la[p + 1] : peak;
      toSteps(s.steps[p][b][0], a);
      toSteps(s.steps[p][b][1], lb[b < 3 || p == NUM_PARTS - 1 ? p : p + 1]);
    }
  }
  for (int v = 0; v < NUM_VOICES; v++) {
    const VSound &vs = v ? st.b : st.a;
    float *q = s.vp[v];
    q[P_CUTOFF] = vs.cut; q[P_RESO] = vs.res; q[P_ENVMOD] = vs.env; q[P_DECAY] = vs.dec; q[P_ACCENT] = vs.acc;
    q[P_WAVE] = vs.wave; q[P_TUNING] = 0.5f; q[P_DRIVE] = vs.drive; q[P_DSEND] = vs.send; q[P_SUB] = vs.sub;
  }
  s.gp[P_TEMPO - NUM_VPARAMS]  = bpmToParam(st.bpm);
  s.gp[P_DTIME - NUM_VPARAMS]  = (st.div + 0.5f) / 6.0f;
  s.gp[P_DFB - NUM_VPARAMS]    = st.fb;
  s.gp[P_REVERB - NUM_VPARAMS] = st.rev;
}

// ---------------------------------------------------------------- start-up
void storageSetup(bool factory) {
  for (int b = 0; b < NUM_BUFS; b++) { bufSong[b] = -1; bufDirty[b] = false; }
  fsOk = LittleFS.begin();
  if (!fsOk) Serial.println("storage: no flash file system (build with flash=4194304_2097152); nothing is saved");
  if (fsOk) {
    LittleFS.mkdir("/songs");
    Dir d = LittleFS.openDir("/songs");
    while (d.next()) {
      int num = atoi(d.fileName().c_str()) - 1;
      if (num < 0 || num >= NUM_SONGS || d.fileSize() != sizeof(SongData)) continue;
      File f = d.openFile("r");
      SongData *hdr = &g.songs[1];                // a spare buffer to read the header into
      size_t n = f.read((uint8_t *)hdr, offsetof(SongData, bars));
      f.close();
      if (n != offsetof(SongData, bars) || hdr->magic != SONG_MAGIC) continue;
      exists[num] = true;
      memcpy(names[num], hdr->name, NAME_LEN); names[num][NAME_LEN] = 0;
    }
    rebuildOrder();
  }
  // first start (or FUNC + ALT held at power-up): write the factory songs
  bool none = count == 0;
  if (fsOk && (none || factory)) {
    for (int n = 0; n < 8; n++) {
      factorySong(n, g.songs[0]);
      writeSong(n, g.songs[0]);
    }
    Serial.printf("storage: %s factory songs 1-8\n", none ? "wrote the" : "restored the");
  }
  // load the first song into buffer 0
  int first = storageSongAt(0);
  if (first < 0 || !storageLoadSong(first, g.songs[0])) {
    factorySong(0, g.songs[0]);                   // no file system: play the factory song from memory
    first = fsOk ? -1 : 0;
  }
  bufSong[0] = first;
  if (!fsOk) { exists[0] = true; strcpy(names[0], g.songs[0].name); rebuildOrder(); }
  g.curBuf = 0;
  g.queuedBuf = -1;
  songToSound(g.songs[0]);
  Serial.printf("storage: %d songs; playing %d %s\n", count, first + 1, g.songs[0].name);
}
