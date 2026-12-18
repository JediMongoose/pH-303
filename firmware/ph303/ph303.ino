// ============================================================================
//  pH-303 — a two-voice TB-303 style synth for the
//  Raspberry Pi Pico 2 W
//
//  core 0: key matrix + encoders, pots, 24 WS2812B LEDs, OLED, MIDI, songs on flash
//  core 1: two Open303-based voices, the part sequencer, delay and reverb,
//          stereo I2S out to the PCM5102A
//
//  Build: arduino-pico core (Earle Philhower), board "Raspberry Pi Pico 2W",
//  libraries "Adafruit NeoPixel" and "Adafruit GFX Library":
//    arduino-cli compile --fqbn rp2040:rp2040:rpipico2w:opt=Optimize2,freq=200,flash=4194304_2097152
//  See README.md ("Firmware").
// ============================================================================
#include "shared.h"

Shared g;
EventQueue events;

bool uiFactoryKeysHeld();     // ui.cpp

// core 1 must wait until core 0 has loaded the song
static volatile bool core0Ready = false;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 2000) delay(10);   // give USB serial a moment so the start-up messages are seen
  Serial.println("pH-303");

  param(0, P_VOLUME) = 110 / 127.0f;      // 127 runs into the soft limiter
  param(0, P_MIX)    = 0.0f;          // voice A only: bring B in with MIX A/B
  g.editVoice = 0;
  g.clockMode = CLOCK_AUTO;
  g.pendingPart = -1;
  g.playStep = -1;
  g.playBar = -1;

  bool factory = uiFactoryKeysHeld();
  if (factory) Serial.println("FUNC + ALT held at start: the factory songs 1-8 are written again");
  storageSetup(factory);              // the first song and its sound
  g.curPart = 0;
  while (g.curPart < NUM_PARTS - 1 && curSong().bars[g.curPart] == 0) g.curPart = g.curPart + 1;
  uiSetup();
  midiSetup();
  core0Ready = true;
  webSetup();                         // Wi-Fi after the sound has started: joining takes a while
}

void loop() {
  midiPoll();
  uiLoop();
  webLoop();
}

void setup1() {
  while (!core0Ready) delay(1);
  engineSetup();
}

void loop1() {
  engineLoop();
}
