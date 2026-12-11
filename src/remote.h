// SPDX-License-Identifier: GPL-2.0-or-later
// Clone ID (docs/FEATURE_EXPLORATION.md): learn a paired remote's ID by
// listening to it, from the serial console only for now (decided, John,
// 2026-12-09). The rule for "one remote heard" is bridge::LearnTally
// (lib/bridgecore/learn.*). Not "learn.h": that name is the library's.
//
// Flow: `remote learn` listens on ch 33 for up to 30 s while the user presses
// a group button and an arrow on the remote; the result is printed; `remote
// save` keeps the ID (radio::saveLearned), `remote cancel` drops it. Nothing
// is sent while listening: loop() holds the queue, and jobs added meanwhile
// wait; a schedule due meanwhile is skipped (schedules.cpp). The ID is never printed or served.
#pragma once
#include <Arduino.h>

namespace remote {

// Start listening. Prints why not (no radio, queue busy) and returns false.
bool learn();
// Step the listen from loop(); prints the result when it ends.
void poll();
// True while listening: loop() doesn't step the send queue meanwhile.
bool listening();
// Keep the ID heard by the last `remote learn`, or drop it.
bool save();
void cancel();
// Print where the ID in use came from, and any learn waiting for `save`.
void printStatus();

}  // namespace remote
