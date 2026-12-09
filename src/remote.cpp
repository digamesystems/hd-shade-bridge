// SPDX-License-Identifier: GPL-2.0-or-later
#include "remote.h"
#include <learn.h>
#include <time.h>
#include "radio.h"
#include "txqueue.h"

namespace remote {

static const uint32_t LISTEN_MS = 30000;
// Once one remote has been heard enough, stop this long after its last frame
// (the press has ended) rather than wait out the window.
static const uint32_t QUIET_MS = 1500;

static bridge::LearnTally tally;
static bool active = false, pending = false;
static uint32_t t0, lastGroupMs;
static uint8_t heardId[2];  // private: never printed or served
static uint8_t heardGroups;

static String groupText(uint8_t groups) {
  String s;
  for (int g = 1; g <= 4; g++)
    if (groups & (1 << (g - 1))) s += (s.isEmpty() ? "" : "+") + String(g);
  return s;
}

// "YYYY-MM-DD" in the bridge's time zone, or "" before NTP has set the clock.
static String today() {
  time_t now = time(nullptr);
  if (now < 1700000000) return String();
  struct tm t;
  localtime_r(&now, &t);
  char buf[11];
  strftime(buf, sizeof buf, "%Y-%m-%d", &t);
  return String(buf);
}

bool learn() {
  if (active) {
    Serial.println("Already listening.");
    return false;
  }
  if (!radio::present()) {
    Serial.println("No nRF24 answered at boot, so there's nothing to listen with.");
    return false;
  }
  if (txq::busy()) {
    Serial.println("The queue is sending; try again when it's idle ('queue').");
    return false;
  }
  tally.reset();
  pending = false;
  active = true;
  t0 = lastGroupMs = millis();
  radio::startListening();
  Serial.println("Listening on ch 33 for up to 30 s. On the remote, press a group button (green light),\n"
                 "then hold an arrow for a moment. Keep other Platinum remotes still.");
  return true;
}

static void finish() {
  active = false;
  radio::stopListening();
  int frames;
  bridge::LearnTally::Outcome o = tally.outcome();
  tally.best(heardId, &frames, &heardGroups);
  switch (o) {
    case bridge::LearnTally::ONE_REMOTE:
      pending = true;
      // The ID isn't shown (John, 2026-12-09: shown while testing 0.5.6, then removed).
      Serial.printf("Heard one remote: %d group frames, group %s.\n", frames, groupText(heardGroups).c_str());
      if (radio::isCurrent(heardId)) Serial.println("It's the remote ID the bridge already uses.");
      Serial.println("Type 'remote save' to use it from now on, or 'remote cancel'.");
      break;
    case bridge::LearnTally::TWO_REMOTES:
      Serial.println("Heard more than one remote, so nothing was kept. Try again with one remote.");
      break;
    case bridge::LearnTally::TOO_FEW:
      Serial.printf("Heard only %d group frames from a remote; hold the arrow a little longer and try again.\n",
                    frames);
      break;
    case bridge::LearnTally::NOTHING:
      if (tally.otherFrames())
        Serial.println("Heard a remote, but not in group mode: press a group button first (green light), "
                       "then an arrow.");
      else
        Serial.println("Heard no remote. Hold it closer to the bridge and try again.");
      break;
  }
  Serial.print("> ");
}

void poll() {
  if (!active) return;
  uint8_t p[5];
  while (radio::readFrame(p))
    if (tally.feed(p)) lastGroupMs = millis();
  uint32_t now = millis();
  bool heardEnough = tally.outcome() == bridge::LearnTally::ONE_REMOTE;
  if (now - t0 >= LISTEN_MS || (heardEnough && now - lastGroupMs >= QUIET_MS)) {
    Serial.println();
    finish();
  }
}

bool listening() { return active; }

bool save() {
  if (!pending) {
    Serial.println("Nothing to save: run 'remote learn' first.");
    return false;
  }
  pending = false;
  if (!radio::saveLearned(heardId, today())) {
    Serial.println("Couldn't write the ID to flash.");
    return false;
  }
  Serial.printf("Saved. The bridge now sends with the learned remote ID (radio: %s).\n", radio::state());
  return true;
}

void cancel() {
  if (active) {
    active = false;
    radio::stopListening();
  }
  pending = false;
  Serial.println("Nothing kept.");
}

void printStatus() {
  const char *src = radio::idSource();
  if (!strcmp(src, "learned")) {
    String day = radio::learnedOn();
    Serial.printf("Remote ID: learned from a remote%s%s.\n", day.isEmpty() ? "" : " on ", day.c_str());
  } else if (!strcmp(src, "borrowed")) {
    Serial.println("Remote ID: borrowed from HD_Remote_Clone's flash on this board.");
  } else {
    Serial.println("Remote ID: none. 'remote learn' to learn one from a paired remote.");
  }
  if (active) Serial.println("Listening for a remote now.");
  else if (pending) Serial.println("A learned remote is waiting: 'remote save' or 'remote cancel'.");
}

}  // namespace remote
