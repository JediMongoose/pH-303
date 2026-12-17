// ============================================================================
//  MIDI — UART0, 31250 baud: in on GP13 (runs on core 0), out on GP12.
//  In: Clock/Start/Stop/Continue -> sequencer sync, notes -> live play /
//  transpose, CCs -> sound parameters. Out: clock and start / stop while the
//  internal clock runs (sent by the engine, engine.cpp).
// ============================================================================
#include <Arduino.h>
#include "shared.h"

void uiParamChangedExternally(int param);   // ui.cpp: re-arm pot pickup

static uint8_t  status = 0, data[2], need = 0, have = 0;
static uint32_t lastActivity = 0;

void midiSetup() {
  Serial1.setRX(MIDI_RX_PIN);
  Serial1.setTX(MIDI_TX_PIN);
  Serial1.setFIFOSize(256);
  Serial1.begin(31250);
  gpio_pull_up(MIDI_RX_PIN);               // idle-high when nothing is connected (no noise)
}

bool midiActivity() { return millis() - lastActivity < 40; }

// Voice for a channel message, or -1 to ignore it.
// MIDI_CHANNEL 0 = omni, played on the voice the panel has selected (A/B);
// otherwise channel MIDI_CHANNEL -> voice A and MIDI_CHANNEL + 1 -> voice B.
static int voiceFor(uint8_t st) {
  if (MIDI_CHANNEL == 0) return g.editVoice;
  int ch = (st & 0x0F) + 1;
  if (ch == MIDI_CHANNEL) return 0;
  if (ch == MIDI_CHANNEL + 1) return 1;
  return -1;
}

// debug counters (printed with the stats every 2 s)
static uint32_t nBytes, nClock, nStartStop, nNote, nCC;

static void setParamFromCC(int v, int p, uint8_t d) {
  param(v, p) = d / 127.0f;
  uiParamChangedExternally(p);
}

static void handleMessage(uint8_t st, uint8_t d1, uint8_t d2) {
  int v = voiceFor(st);
  if (v < 0) return;
  if ((st & 0xF0) == 0x90) nNote++;
  if ((st & 0xF0) == 0xB0) nCC++;
  switch (st & 0xF0) {
    case 0x90:
      if (d2) { events.push(EV_NOTE_ON, d1, d2, v); break; }
      [[fallthrough]];                     // velocity 0 = note off
    case 0x80: events.push(EV_NOTE_OFF, d1, 0, v); break;
    case 0xE0: events.push(EV_PITCH_BEND, d1, d2, v); break;
    case 0xB0:
      switch (d1) {                        // same CC map as ESP32_Open303
        case 74: setParamFromCC(v, P_CUTOFF, d2); break;
        case 71: setParamFromCC(v, P_RESO,   d2); break;
        case 75: setParamFromCC(v, P_ENVMOD, d2); break;
        case 72: setParamFromCC(v, P_DECAY,  d2); break;
        case 76: setParamFromCC(v, P_ACCENT, d2); break;
        case 70: setParamFromCC(v, P_WAVE,   d2 >= 64 ? 127 : 0); break;   // saw / square
        case 7:  setParamFromCC(v, P_VOLUME, d2); break;
        case 8:  setParamFromCC(v, P_MIX,    d2); break;   // balance = A/B mix
        case 77: setParamFromCC(v, P_DRIVE,  d2); break;   // distortion
        case 78: setParamFromCC(v, P_DSEND,  d2); break;   // delay send
        case 79: setParamFromCC(v, P_DTIME,  d2); break;   // delay time (6 divisions)
        case 80: setParamFromCC(v, P_DFB,    d2); break;   // delay feedback
        case 81: setParamFromCC(v, P_SUB,    d2); break;   // sub oscillator
        case 91: setParamFromCC(v, P_REVERB, d2); break;   // reverb (the usual CC)
        case 120: case 123: events.push(EV_ALL_NOTES_OFF); break;
      }
      break;
  }
}

void midiPrintStats() {
  Serial.printf("midi in: %lu bytes, %lu clock, %lu start/stop, %lu notes, %lu CC\n",
                (unsigned long)nBytes, (unsigned long)nClock, (unsigned long)nStartStop, (unsigned long)nNote, (unsigned long)nCC);
}

static void handleByte(uint8_t b) {
  nBytes++;
  if (b == 0xF8) nClock++;
  else if (b == 0xFA || b == 0xFB || b == 0xFC) nStartStop++;
  if (b >= 0xF8) {                         // real-time: may appear anywhere
    if (g.clockMode == CLOCK_INTERNAL) return;
    switch (b) {
      case 0xF8: events.push(EV_MIDI_CLOCK); break;
      case 0xFA: events.push(EV_MIDI_START); break;
      case 0xFB: events.push(EV_MIDI_CONTINUE); break;
      case 0xFC: events.push(EV_MIDI_STOP); break;
    }
    return;
  }
  if (b & 0x80) {                          // status byte
    if (b >= 0xF0) {                       // system common: cancels running status
      status = 0;
      need = (b == 0xF2) ? 2 : (b == 0xF1 || b == 0xF3) ? 1 : 0;
      have = 0;
      if (need) status = b;
      return;
    }
    status = b; have = 0;
    uint8_t hi = b & 0xF0;
    need = (hi == 0xC0 || hi == 0xD0) ? 1 : 2;
    return;
  }
  if (!status) return;                     // data without status (e.g. inside SysEx)
  data[have++] = b;
  if (have >= need) {
    if (status < 0xF0) handleMessage(status, data[0], need > 1 ? data[1] : 0);
    else status = 0;                       // song position etc.: ignored
    have = 0;                              // keep running status
  }
}

void midiPoll() {
  int n = 0;
  while (Serial1.available() && n++ < 64) {
    handleByte((uint8_t)Serial1.read());
    lastActivity = millis();
  }
}
