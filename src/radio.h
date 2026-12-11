// SPDX-License-Identifier: GPL-2.0-or-later
// nRF24 for Platinum frames (ID ID MODE GROUP ACTION): sending, and listening
// while learning a remote's ID (Clone ID).
//
// RF behaviour is HD_Remote_Clone's, unchanged (CLAUDE.md, "Design rules"; docs/RF_CHECK.md):
// air settings from src/rf_tools.cpp prepareWake(), sending from
// rotateBurst(), receive settings from applyCommon() / applyRx(), pins from
// include/pins.h. Frames go out only with an nRF24 present and a remote ID;
// otherwise the bridge is a dry run.
//
// The remote ID: one learned from a remote (namespace "bridge", key "rid"),
// else the one HD_Remote_Clone's firmware stored on this board ("hd"/"rid",
// read only). Decided (John, 2026-12-09): the learned ID comes first. IDs are
// private: never printed or served.
#pragma once
#include <Arduino.h>

namespace radio {

// Probe the nRF24 and load the remote ID. Call once from setup().
void begin();
// True when frames are transmitted; false = dry run (frames printed only).
bool live();
// True when an nRF24 answered at boot (needed to listen as well as to send).
bool present();
// "live", "off" (turned off on serial), "no radio" or "no remote ID".
const char *state();
// Transmit on/off (RAM only; on at boot when the radio and ID are there).
void setEnabled(bool on);
// Apply the Platinum air settings, as prepareWake() does before every command.
void prepare();
// Send one frame back to back for `ms`, ch 33/52/71 in rotation starting at
// 33, as rotateBurst() does. Blocks for `ms`. Returns the packets sent.
uint32_t sendPhase(uint8_t mode, uint8_t group, uint8_t action, uint32_t ms);

// Where the ID in use came from: "learned", "borrowed" (HD_Remote_Clone's) or
// "none"; and the day it was learned ("YYYY-MM-DD", "" if unknown).
const char *idSource();
String learnedOn();
// True if `id` is the ID in use (compares without revealing it).
bool isCurrent(const uint8_t id[2]);

// Listening, for Clone ID: HD_Remote_Clone's sniff setup (applyCommon() +
// applyRx()), on ch 33. prepare() switches back before the next send.
void startListening();
// Read one 5-byte payload if one has arrived.
bool readFrame(uint8_t p[5]);
void stopListening();

// Save an ID learned from a remote and use it from now on; `day` is
// "YYYY-MM-DD" or "". forgetLearned() deletes it (back to the borrowed ID).
bool saveLearned(const uint8_t id[2], const String &day);
bool forgetLearned();

}  // namespace radio
