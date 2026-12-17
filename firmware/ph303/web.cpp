// ============================================================================
//  Web page (core 0): write the songs from a phone or computer over Wi-Fi.
//  The sequencer keeps running on the Pico; the page reads and writes the
//  shared state (polling, no WebSocket).
//
//  What it does: the song list (load, new, copy, rename, delete), the part
//  editor (notes of every bar, both voices; part lengths), the sound (every
//  parameter, also SUB and delay TIME, which the panel doesn't reach), a
//  backup of all songs as one file and restoring it, the factory songs, and
//  the Wi-Fi network.
//
//  Edits go straight into the song playing and are saved while stopped, as
//  the panel's. Anything that writes flash at once (new, copy, delete,
//  rename of a song not loaded, restore, factory songs) needs the machine
//  stopped: a flash write pauses the audio core.
//
//  Wi-Fi: joins the network set on the page (or in wifi_secrets.h). If there
//  is none, or it can't be joined within 20 s, the Pico makes its own network
//  "pH-303" with a captive portal that opens the page by itself.
// ============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LEAmDNS.h>
#include <DNSServer.h>
#include <LittleFS.h>
#include "shared.h"

#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"         // #define WIFI_SSID "..."  #define WIFI_PASS "..."
#endif

#if WEB_ENABLED

#define AP_SSID  "ph303"
#define AP_PASS  "12345678"        // at least 8 characters
#define HOSTNAME "ph303"

extern const char WEB_PAGE[];     // web_page.cpp

static WebServer srv(80);
static DNSServer dns;
enum NetMode : uint8_t { N_OFF, N_AP, N_JOIN, N_STA };
static NetMode  mode = N_OFF;
static uint32_t modeAt = 0;          // when the mode began (join timeout)
static uint32_t pendingJoinAt = 0;   // join requested from the page, after the reply has gone
static bool     srvStarted = false;
static String   ssid, pass;          // network to join ("" = none: stay on our own)

// one song's worth of scratch space (copy, new, rename, backup, restore): core 0 only
static struct { uint32_t num; SongData s; } rec;

// a previewed note is let go after this
static int8_t   prevNote = -1, prevVoice = 0;
static uint32_t prevOffAt = 0;

// ---------------------------------------------------------------- network settings
// Saved in LittleFS (/wifi.txt: SSID line, password line), set from the page.
// Falls back to wifi_secrets.h when nothing is saved.
static const char *WIFI_FILE = "/wifi.txt";
static void loadCreds() {
  ssid = pass = "";
  File f = LittleFS.open(WIFI_FILE, "r");
  if (f) {
    ssid = f.readStringUntil('\n');
    pass = f.readStringUntil('\n');
    f.close();
  }
#ifdef WIFI_SSID
  if (!ssid.length()) { ssid = WIFI_SSID; pass = WIFI_PASS; }
#endif
}
static void saveCreds(const String &s, const String &p) {
  audioMute(true);                       // flash writes pause core 1
  if (!s.length()) LittleFS.remove(WIFI_FILE);
  else {
    File f = LittleFS.open(WIFI_FILE, "w");
    if (f) { f.print(s); f.print('\n'); f.print(p); f.print('\n'); f.close(); }
  }
  audioMute(false);
}

static String ipStr() { return (mode == N_AP ? WiFi.softAPIP() : WiFi.localIP()).toString(); }

static void mdnsRestart() {
  MDNS.end();
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
}

// our own network, with a captive portal: every name resolves to us, so
// phones open the page by themselves when they join
static void startAP() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  mode = N_AP; modeAt = millis();
  mdnsRestart();
  Serial.printf("web: own network \"%s\" (password %s), open http://%s/\n", AP_SSID, AP_PASS, ipStr().c_str());
  uiMessage("WIFI " AP_SSID " " AP_PASS, ipStr().c_str());
}

static void startJoin() {
  dns.stop();
  WiFi.disconnect();
  WiFi.mode(WIFI_STA);
  WiFi.beginNoBlock(ssid.c_str(), pass.c_str());
  mode = N_JOIN; modeAt = millis();
  Serial.printf("web: joining \"%s\"...\n", ssid.c_str());
}

// ---------------------------------------------------------------- helpers
static int argInt(const char *name, int def = -1) {
  return srv.hasArg(name) ? srv.arg(name).toInt() : def;
}
static int hexNib(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static int hexByte(const String &s, int i) { return hexNib(s[i]) * 16 + hexNib(s[i + 1]); }
static void sendText(const String &s, int code = 200) {
  srv.sendHeader("Cache-Control", "no-store");
  srv.send(code, "text/plain", s);
}
static void sendJson(const String &s) {
  srv.sendHeader("Cache-Control", "no-store");
  srv.send(200, "application/json", s);
}
static void bad() { srv.send(400, "text/plain", "bad request"); }
// 409: the page tells the user (stop first, no room, ...)
static void refuse(const char *why) { sendText(why, 409); }
static bool stoppedOr409() {
  if (g.playing) { refuse("Stop the pH-303 first: this writes to flash, which pauses the sound."); return false; }
  return true;
}

static String jsonStr(const char *s) {
  String o = "\"";
  for (; *s; s++) { char c = *s; if (c == '"' || c == '\\') o += '\\'; if ((uint8_t)c >= 32) o += c; }
  return o + '"';
}

// a song name from the page: printable ASCII, at most NAME_LEN characters
static void cleanName(char *out, const String &in) {
  int n = 0;
  for (unsigned i = 0; i < in.length() && n < NAME_LEN; i++) {
    char c = in[i];
    if (c >= 32 && c < 127) out[n++] = c;
  }
  while (n > 0 && out[n - 1] == ' ') n--;
  out[n] = 0;
}

static int curNum() { return bufSong[g.curBuf]; }

// ---------------------------------------------------------------- state
static void hState() {
  String s;
  s.reserve(900);
  char b[160];
  int q = g.queuedBuf >= 0 ? bufSong[g.queuedBuf] : -1;
  snprintf(b, sizeof b, "{\"pl\":%d,\"ext\":%d,\"bpm\":%.1f,\"ev\":%d,\"sn\":%d,\"q\":%d,\"cp\":%d,\"pp\":%d,\"st\":%d,\"br\":%d,",
           g.playing, g.extClock, g.extClock ? g.extBpm : paramToBpm(param(0, P_TEMPO)), g.editVoice, curNum(), q,
           g.curPart, g.pendingPart, g.playStep, g.playBar);
  s += b;
  snprintf(b, sizeof b, "\"gen\":%lu,\"lg\":%lu,\"dirty\":%d,\"fs\":%d,\"nm\":",
           (unsigned long)storageGeneration(), (unsigned long)storageListGeneration(), storageAnyDirty(), storageOk());
  s += b;
  s += jsonStr(curSong().name);
  s += ",\"bars\":[";
  for (int p = 0; p < NUM_PARTS; p++) { if (p) s += ','; s += curSong().bars[p]; }
  s += "],\"vp\":[";
  for (int v = 0; v < NUM_VOICES; v++) {
    s += v ? ",[" : "[";
    for (int p = 0; p < NUM_VPARAMS; p++) { if (p) s += ','; s += String((float)g.vparams[v][p], 3); }
    s += ']';
  }
  s += "],\"gp\":[";
  for (int p = 0; p < NUM_GPARAMS; p++) { if (p) s += ','; s += String((float)g.gparams[p], 3); }
  s += "]}";
  sendJson(s);
}

// ---------------------------------------------------------------- songs
static void hSongs() {
  String s = "{\"lg\":" + String(storageListGeneration()) + ",\"songs\":[";
  for (int i = 0; i < storageSongCount(); i++) {
    int num = storageSongAt(i);
    if (i) s += ',';
    s += "[" + String(num) + "," + jsonStr(storageShownName(num)) + "]";
  }
  // the song playing is listed even when it isn't on flash (no file system)
  s += "]}";
  sendJson(s);
}

static void hName() {
  int n = argInt("n");
  if (n < 0 || (!storageExists(n) && n != curNum())) return bad();
  char nm[NAME_LEN + 1];
  cleanName(nm, srv.arg("s"));
  if (!nm[0]) return bad();
  int b = storageBufOf(n);
  if (b >= 0) {                                    // loaded: renamed in memory, saved with the song
    memcpy(g.songs[b].name, nm, NAME_LEN + 1);
    storageMarkDirty(b);
  } else {
    if (!stoppedOr409()) return;
    if (!storageLoadSong(n, rec.s)) return refuse("Could not read that song.");
    memcpy(rec.s.name, nm, NAME_LEN + 1);
    if (!storageWrite(n, rec.s)) return refuse("Saving failed (flash full?).");
  }
  sendText("ok");
}

// ---------------------------------------------------------------- the part editor
// a part as text: "<song> <bars> <steps>", steps = 8 bars x 2 voices x 16 steps,
// each step 4 hex digits: note, flags (ST_* | SF_ACCENT | SF_SLIDE)
static void hPartGet() {
  int p = argInt("p");
  if (p < 0 || p >= NUM_PARTS) return bad();
  const SongData &s = curSong();
  String r;
  r.reserve(MAX_BARS * NUM_VOICES * NUM_STEPS * 4 + 16);
  r += String(curNum()) + " " + String(s.bars[p]) + " ";
  char b[5];
  for (int bar = 0; bar < MAX_BARS; bar++)
    for (int v = 0; v < NUM_VOICES; v++)
      for (int i = 0; i < NUM_STEPS; i++) {
        const Step &st = s.steps[p][bar][v][i];
        snprintf(b, sizeof b, "%02x%02x", st.note, st.flags);
        r += b;
      }
  sendText(r);
}

static void hPartSet() {
  int p = argInt("p"), bars = argInt("b"), sn = argInt("sn", -2);
  const String &d = srv.arg("d");
  if (p < 0 || p >= NUM_PARTS || bars < 0 || bars > MAX_BARS) return bad();
  if (sn != curNum()) return refuse("Another song is playing now: the page has reloaded it.");
  if (d.length() && d.length() != MAX_BARS * NUM_VOICES * NUM_STEPS * 4) return bad();
  SongData &s = curSong();
  if (d.length()) {
    int o = 0;
    for (int bar = 0; bar < MAX_BARS; bar++)
      for (int v = 0; v < NUM_VOICES; v++)
        for (int i = 0; i < NUM_STEPS; i++, o += 4) {
          Step st;
          st.note  = constrain(hexByte(d, o), 0, 127);
          st.flags = hexByte(d, o + 2) & (ST_KIND | SF_ACCENT | SF_SLIDE);
          if ((st.flags & ST_KIND) == 3) st.flags = ST_REST;
          s.steps[p][bar][v][i] = st;              // the engine reads a step at a time: no lock needed
        }
  }
  s.bars[p] = bars;
  storageMarkDirty(g.curBuf);
  sendText(String(storageGeneration()));
}

// ---------------------------------------------------------------- sound
static void hParam() {
  int v = argInt("v", 0), p = argInt("p");
  if (v < 0 || v >= NUM_VOICES || p < 0 || p >= NUM_PARAMS || !srv.hasArg("x")) return bad();
  param(v, p) = constrain(srv.arg("x").toFloat(), 0.0f, 1.0f);
  if (v == g.editVoice) uiParamChangedExternally(p);
  sendText("ok");
}

// ---------------------------------------------------------------- commands
static void hCmd() {
  String c = srv.arg("c");
  int n = argInt("n");
  if (c == "play")       events.push(EV_PLAY_TOGGLE);
  else if (c == "stop")  events.push(EV_STOP);
  else if (c == "voice" && (n == 0 || n == 1)) uiSetVoice(n);
  else if (c == "part" && n >= 0 && n < NUM_PARTS) {
    if (!curSong().bars[n]) return refuse("That part is empty: give it a length first.");
    uiSelectPart(n);
  } else if (c == "load" && (storageExists(n) || n == curNum())) {
    uiLoadSong(n);
    if (g.queuedBuf < 0 && curNum() != n) return refuse("No room to load it: stop, so the edited songs are saved.");
  } else if (c == "prev" && n >= 0 && n < 128) {          // hear a note (while stopped)
    int v = argInt("v", g.editVoice) & 1;
    if (g.playing) return sendText("ok");
    if (prevNote >= 0) events.push(EV_NOTE_OFF, prevNote, 0, prevVoice);
    events.push(EV_NOTE_ON, n, argInt("a", 0) > 0 ? 127 : 90, v);
    prevNote = n; prevVoice = v; prevOffAt = millis() + 250;
  } else if (c == "new" || c == "copy") {
    if (!stoppedOr409()) return;
    int to = storageFreeSlot();
    if (to < 0) return refuse("All song slots are used: delete one first.");
    if (c == "new") songClear(rec.s, "NEW SONG");
    else {
      if (!storageSnapshot(n, rec.s)) return bad();
      if (strlen(rec.s.name) < NAME_LEN - 1) strcat(rec.s.name, "+");    // tell the copy apart
    }
    if (c == "new") rec.s.bars[0] = 1;
    if (!storageWrite(to, rec.s)) return refuse("Saving failed (flash full?).");
    return sendText(String(to));
  } else if (c == "del") {
    if (!stoppedOr409()) return;
    if (n == curNum()) return refuse("That song is loaded: load another one first.");
    if (!storageDelete(n)) return refuse("Could not delete that song.");
  } else if (c == "factory") {
    if (!stoppedOr409()) return;
    storageFactory(rec.s);
    if (curNum() >= 0 && curNum() < 8) uiReloadCurrent();
    uiMessage("FACTORY SONGS", "1-8 RESTORED");
  } else if (c == "save") {
    if (!stoppedOr409()) return;
    storageSaveAll();
  } else return bad();
  sendText("ok");
}

// ---------------------------------------------------------------- backup / restore
// The backup file: "pH303BAK", song count, record size, then per song its number and SongData.
struct BackupHeader { char magic[8]; uint32_t count, recSize; };

static void hBackup() {
  BackupHeader h;
  memcpy(h.magic, "pH303BAK", 8);
  h.count = storageSongCount();
  h.recSize = sizeof(rec);
  srv.sendHeader("Cache-Control", "no-store");
  srv.sendHeader("Content-Disposition", "attachment; filename=\"pH-303 songs.bin\"");
  srv.setContentLength(sizeof(h) + h.count * sizeof(rec));
  srv.send(200, "application/octet-stream", "");
  srv.sendContent((const char *)&h, sizeof(h));
  for (uint32_t i = 0; i < h.count; i++) {
    int num = storageSongAt(i);
    if (!storageSnapshot(num, rec.s)) songClear(rec.s, "DAMAGED");
    rec.num = num;
    rec.s.magic = SONG_MAGIC; rec.s.version = SONG_VERSION; rec.s.size = sizeof(SongData);
    rec.s.checksum = storageChecksumOf(rec.s);    // as on flash: a restore checks it
    srv.sendContent((const char *)&rec, sizeof(rec));
  }
}

// the upload arrives in pieces: header, then whole records, each checked and put aside
static struct {
  bool ok, started;
  uint32_t got, songs;            // bytes taken into the current item, songs taken
  BackupHeader h;
  String err;
} up;

static void restoreFail(const char *why) {
  if (up.ok && up.started) storageRestoreAbort();
  up.ok = false;
  if (!up.err.length()) up.err = why;
}

static void hUpload() {
  HTTPUpload &u = srv.upload();
  if (u.status == UPLOAD_FILE_START) {
    up.ok = true; up.started = false; up.got = 0; up.songs = 0; up.err = "";
    if (g.playing) { restoreFail("Stop the pH-303 first: restoring writes to flash."); return; }
    if (!storageRestoreBegin()) { restoreFail("No flash file system."); return; }
    up.started = true;
  } else if (u.status == UPLOAD_FILE_WRITE && up.ok) {
    const uint8_t *p = u.buf;
    size_t n = u.currentSize;
    while (n && up.ok) {
      if (up.got < sizeof(BackupHeader)) {                  // the header
        size_t k = min(n, sizeof(BackupHeader) - up.got);
        memcpy((uint8_t *)&up.h + up.got, p, k);
        up.got += k; p += k; n -= k;
        if (up.got == sizeof(BackupHeader)) {
          if (memcmp(up.h.magic, "pH303BAK", 8) || up.h.recSize != sizeof(rec) || up.h.count > NUM_SONGS)
            restoreFail("That isn't a pH-303 backup (or it is from another firmware version).");
        }
        continue;
      }
      uint32_t at = up.got - sizeof(BackupHeader);          // inside a record
      size_t k = min(n, sizeof(rec) - at);
      memcpy((uint8_t *)&rec + at, p, k);
      up.got += k; p += k; n -= k;
      if (at + k == sizeof(rec)) {
        up.got = sizeof(BackupHeader);
        if (up.songs >= up.h.count) { restoreFail("The backup is longer than it says."); break; }
        if (rec.num >= NUM_SONGS || !storageValid(rec.s)) { restoreFail("A song in the backup is damaged."); break; }
        if (!storageRestoreAdd(rec.num, rec.s)) { restoreFail("Not enough room on flash to restore."); break; }
        up.songs++;
      }
    }
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    restoreFail("The upload was cut off.");
  }
}

static void hRestoreDone() {
  if (up.ok && (up.songs != up.h.count || up.got != sizeof(BackupHeader))) restoreFail("The backup is cut short.");
  if (!up.ok) return refuse(up.err.c_str());
  if (!up.songs) { storageRestoreAbort(); return refuse("The backup has no songs."); }
  storageRestoreCommit();
  uiReloadCurrent();
  uiMessage("BACKUP RESTORED", (String(up.songs) + " SONGS").c_str());
  Serial.printf("web: restored %lu songs\n", (unsigned long)up.songs);
  sendText(String(up.songs));
}

// ---------------------------------------------------------------- Wi-Fi
static void hWifiGet() {
  const char *m = mode == N_AP ? "ap" : mode == N_JOIN ? "joining" : mode == N_STA ? "sta" : "off";
  String r = String("{\"mode\":\"") + m + "\",\"ssid\":" + jsonStr(ssid.c_str()) + ",\"ip\":\"" + ipStr() +
             "\",\"ap\":" + jsonStr(AP_SSID) + ",\"host\":\"" HOSTNAME ".local\"}";
  sendJson(r);
}

// join a network (s = SSID, p = password); s empty = forget it and stay on our own
static void hWifiSet() {
  String s = srv.arg("s"), p = srv.arg("p");
  s.trim();
  if (s.length() > 32 || p.length() > 63 || (p.length() && p.length() < 8)) return bad();
  saveCreds(s, p);
  ssid = s; pass = p;
  sendText(s.length() ? "joining" : "own network");
  pendingJoinAt = millis() + 800;          // let the reply reach the browser first
}

// scan: the first call starts it, later calls return the list
static void hScan() {
  static bool scanned = false;
  if (!scanned || srv.hasArg("new")) {
    scanned = true;
    WiFi.scanNetworks(true);
    sendText("busy");
    return;
  }
  int n = WiFi.scanComplete();                       // -1 while scanning
  if (n < 0) { sendText("busy"); return; }
  String r = "[";
  for (int i = 0; i < n; i++) {
    String name = WiFi.SSID(i);
    if (!name.length() || r.indexOf(jsonStr(name.c_str())) >= 0) continue;   // hidden or duplicate
    if (r.length() > 1) r += ',';
    r += "[" + jsonStr(name.c_str()) + "," + String(WiFi.RSSI(i)) + "," + String(WiFi.encryptionType(i) != ENC_TYPE_NONE) + "]";
  }
  r += "]";
  sendJson(r);
}

// captive portal: phones probe a known address when they join; anything that
// isn't for us gets sent to the page
static void redirectHome() {
  srv.sendHeader("Location", String("http://") + ipStr() + "/", true);
  srv.sendHeader("Cache-Control", "no-store");
  srv.send(302, "text/plain", "");
}
static void hRoot() {
  if (mode == N_AP && srv.hostHeader() != ipStr()) return redirectHome();
  srv.sendHeader("Cache-Control", "no-store");
  srv.send(200, "text/html", WEB_PAGE);
}

// ---------------------------------------------------------------- setup / loop
void webSetup() {
  WiFi.setHostname(HOSTNAME);
  loadCreds();
  if (ssid.length()) startJoin(); else startAP();
  srv.on("/", HTTP_GET, hRoot);
  srv.on("/api/wifi", HTTP_GET, hWifiGet);
  srv.on("/api/wifi", HTTP_POST, hWifiSet);
  srv.on("/api/scan", HTTP_GET, hScan);
  srv.on("/api/state", HTTP_GET, hState);
  srv.on("/api/songs", HTTP_GET, hSongs);
  srv.on("/api/name", HTTP_POST, hName);
  srv.on("/api/part", HTTP_GET, hPartGet);
  srv.on("/api/part", HTTP_POST, hPartSet);
  srv.on("/api/prm", HTTP_POST, hParam);
  srv.on("/api/cmd", HTTP_POST, hCmd);
  srv.on("/api/backup", HTTP_GET, hBackup);
  srv.on("/api/restore", HTTP_POST, hRestoreDone, hUpload);
  srv.onNotFound([] {
    if (mode == N_AP) return redirectHome();      // captive portal probes and stray hosts
    srv.send(404, "text/plain", "not found");
  });
}

void webLoop() {
  uint32_t now = millis();
  if (prevNote >= 0 && (int32_t)(now - prevOffAt) >= 0) {
    events.push(EV_NOTE_OFF, prevNote, 0, prevVoice);
    prevNote = -1;
  }
  if (pendingJoinAt && (int32_t)(now - pendingJoinAt) >= 0) {
    pendingJoinAt = 0;
    if (ssid.length()) startJoin(); else startAP();
  }
  switch (mode) {
    case N_JOIN:
      if (WiFi.status() == WL_CONNECTED) {
        mode = N_STA; modeAt = now;
        mdnsRestart();
        Serial.printf("web: joined \"%s\", open http://%s.local/ or http://%s/\n", ssid.c_str(), HOSTNAME, ipStr().c_str());
        uiMessage("WIFI " HOSTNAME ".local", ipStr().c_str());
      } else if (now - modeAt > 20000) {
        Serial.printf("web: \"%s\" not found or wrong password\n", ssid.c_str());
        startAP();
      }
      break;
    case N_STA:
      if (WiFi.status() != WL_CONNECTED) { Serial.println("web: connection lost"); startJoin(); }
      break;
    case N_AP:
      dns.processNextRequest();
      break;
    default: break;
  }
  if (!srvStarted && mode != N_JOIN) { srv.begin(); srvStarted = true; }
  if (srvStarted) srv.handleClient();
  if (mode != N_JOIN) MDNS.update();
}

void webPrintStatus() {
  if (mode == N_JOIN) Serial.printf("web: joining \"%s\"\n", ssid.c_str());
  else if (mode == N_AP) Serial.printf("web: network \"%s\" password %s, http://%s/\n", AP_SSID, AP_PASS, ipStr().c_str());
  else Serial.printf("web: on \"%s\", http://%s.local/ or http://%s/\n", ssid.c_str(), HOSTNAME, ipStr().c_str());
}

void webInfo(WebInfo &w) {
  memset(&w, 0, sizeof w);
  w.mode = mode == N_AP ? 1 : mode == N_JOIN ? 2 : mode == N_STA ? 3 : 0;
  strncpy(w.ssid, mode == N_AP ? AP_SSID : ssid.c_str(), sizeof w.ssid - 1);
  if (mode == N_AP) strncpy(w.pass, AP_PASS, sizeof w.pass - 1);
  strncpy(w.host, HOSTNAME ".local", sizeof w.host - 1);
  if (mode == N_AP || mode == N_STA) strncpy(w.ip, ipStr().c_str(), sizeof w.ip - 1);
}

#else
void webSetup() {}
void webLoop() {}
void webPrintStatus() {}
void webInfo(WebInfo &w) { memset(&w, 0, sizeof w); }
#endif
