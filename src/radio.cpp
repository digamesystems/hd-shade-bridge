// SPDX-License-Identifier: GPL-2.0-or-later
// Checked against HD_Remote_Clone 69d5519 (2026-12-09; RF code unchanged since 30e0c3f): src/rf_tools.cpp
// prepareWake(), rotateBurst(), sendGroup(), sendPosition(), applyCommon(), applyRx(); include/pins.h.
#include "radio.h"
#include <Preferences.h>
#include <RF24.h>
#include <SPI.h>

namespace radio {

// Same on HD_Remote_Clone's breadboard and handheld PCB rev 1 (include/pins.h):
// nRF24 on VSPI (SCK 18, MISO 19, MOSI 23), CE 17, CSN 5.
static const uint8_t PIN_CE = 17, PIN_CSN = 5;
// Both of those boards drive their IR LEDs from GPIO 4 (HIGH = on). The bridge
// never sends IR, so hold it low rather than leave it floating.
static const uint8_t PIN_IR_TX = 4;

// hd_rf.h: kChannels, kAddrWidth, kAddress, kPayloadSize.
static const uint8_t CHANNELS[3] = {33, 52, 71};
static const uint8_t ADDR_WIDTH = 3;
// E7 E7 E7 on air; hd::onAirToRegister() reverses it, which leaves it unchanged.
static uint8_t ADDR_REG[5] = {0xE7, 0xE7, 0xE7, 0, 0};
static const uint8_t PAYLOAD = 5;

// The bridge's own store for a learned ID; HD_Remote_Clone's is "hd"/"rid".
static const char *NS_LEARNED = "bridge";
static const char *KEY_ID = "rid", *KEY_DAY = "riddate";

static RF24 rf(PIN_CE, PIN_CSN);
static bool found = false, haveId = false, enabled = true, learned = false;
static uint8_t remoteId[2];  // private: never printed or served
static String learnedDay;

// The learned ID if there is one, else HD_Remote_Clone's (read only).
static void loadId() {
  Preferences prefs;
  learned = haveId = false;
  learnedDay = "";
  if (prefs.begin(NS_LEARNED, true)) {
    learned = haveId = prefs.isKey(KEY_ID) && prefs.getBytes(KEY_ID, remoteId, 2) == 2;
    if (learned) learnedDay = prefs.getString(KEY_DAY, "");
    prefs.end();
  }
  if (!haveId && prefs.begin("hd", true)) {
    haveId = prefs.isKey("rid") && prefs.getBytes("rid", remoteId, 2) == 2;
    prefs.end();
  }
}

void begin() {
  pinMode(PIN_IR_TX, OUTPUT);
  digitalWrite(PIN_IR_TX, LOW);
  loadId();
  found = rf.begin() && rf.isChipConnected();  // as ensureRadio()
  Serial.printf("Radio: %s", state());
  if (live()) Serial.printf(" (remote ID %s)\n", learned ? "learned from a remote" : "from HD_Remote_Clone's flash");
  else Serial.println(": frames are printed, not sent");
}

bool live() { return found && haveId && enabled; }
bool present() { return found; }

const char *state() {
  if (!found) return "no radio";
  if (!haveId) return "no remote ID";
  return enabled ? "live" : "off";
}

void setEnabled(bool on) { enabled = on; }

// prepareWake(), less the ID check (live() covers it) and the wake payload.
void prepare() {
  if (!found) return;
  rf.stopListening();
  rf.setAutoAck(false);
  rf.setRetries(0, 0);
  rf.disableDynamicPayloads();
  rf.setDataRate(RF24_2MBPS);
  rf.setAddressWidth(ADDR_WIDTH);
  rf.setCRCLength(RF24_CRC_16);
  rf.setPayloadSize(PAYLOAD);
  rf.setPALevel(RF24_PA_HIGH);  // txPa at boot
  rf.openWritingPipe(ADDR_REG);
}

// rotateBurst(), with the payload built from the remote ID.
uint32_t sendPhase(uint8_t mode, uint8_t group, uint8_t action, uint32_t ms) {
  if (!live()) return 0;
  const uint8_t p[PAYLOAD] = {remoteId[0], remoteId[1], mode, group, action};
  uint32_t sent = 0, t0 = millis();
  while (millis() - t0 < ms) {
    rf.setChannel(CHANNELS[sent % 3]);
    rf.write(p, PAYLOAD);
    sent++;
  }
  return sent;
}

const char *idSource() {
  if (!haveId) return "none";
  return learned ? "learned" : "borrowed";
}

String learnedOn() { return learned ? learnedDay : String(); }

bool isCurrent(const uint8_t id[2]) { return haveId && id[0] == remoteId[0] && id[1] == remoteId[1]; }

// applyCommon() with HD_Remote_Clone's default sniff config (ch 33, 2 Mbps,
// width 3, CRC-16, 5 bytes), in the same order, then applyRx().
void startListening() {
  if (!found) return;
  rf.stopListening();
  rf.setAutoAck(false);
  rf.setRetries(0, 0);
  rf.disableDynamicPayloads();
  rf.setDataRate(RF24_2MBPS);
  rf.setChannel(CHANNELS[0]);
  rf.setAddressWidth(ADDR_WIDTH);
  rf.setCRCLength(RF24_CRC_16);
  rf.setPayloadSize(PAYLOAD);
  rf.openReadingPipe(0, ADDR_REG);
  rf.startListening();
}

bool readFrame(uint8_t p[5]) {
  if (!found || !rf.available()) return false;
  rf.read(p, PAYLOAD);
  return true;
}

void stopListening() {
  if (found) rf.stopListening();
}

bool saveLearned(const uint8_t id[2], const String &day) {
  Preferences prefs;
  if (!prefs.begin(NS_LEARNED, false)) return false;
  bool ok = prefs.putBytes(KEY_ID, id, 2) == 2;
  if (ok) prefs.putString(KEY_DAY, day);
  prefs.end();
  if (ok) loadId();
  return ok;
}

bool forgetLearned() {
  Preferences prefs;
  if (!prefs.begin(NS_LEARNED, false)) return false;
  prefs.remove(KEY_ID);
  prefs.remove(KEY_DAY);
  prefs.end();
  loadId();
  return true;
}

}  // namespace radio
