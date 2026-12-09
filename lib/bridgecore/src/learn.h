// SPDX-License-Identifier: GPL-2.0-or-later
// Clone ID (docs/FEATURE_EXPLORATION.md, "Clone ID"): deciding, from frames
// heard while listening, whether exactly one remote was heard, and its ID.
// Decided (John, 2026-12-09): only group-command frames count.
//
// A group command is `ID ID 20 GG AA`, GG one-hot 01/02/04/08 or FF (All),
// AA one of A1..A4 (held) or 21..24 (release tail), as HD_Remote_Clone's
// RF_PROTOCOL.md lists them; that doc credits FF (All) and A2/22 to Christopher
// Spitler's research (github.com/spitcool/hd-platinum-rf). One button press repeats its frame for about
// 0.6 s across ch 33/52/71, so a listener on one channel hears dozens.
//
// Remote IDs are private: callers must never print or serve them.
#pragma once
#include <stdint.h>

namespace bridge {

class LearnTally {
 public:
  static const int MAX_IDS = 8;      // distinct IDs tracked; more are ignored
  static const int MIN_FRAMES = 10;  // frames from one ID needed to accept it

  enum Outcome { NOTHING, TOO_FEW, ONE_REMOTE, TWO_REMOTES };

  void reset();
  // One received 5-byte payload. Returns true if it was a group command.
  bool feed(const uint8_t p[5]);

  // ONE_REMOTE: the leading ID has at least MIN_FRAMES group frames and no
  // other ID has half that many. TWO_REMOTES: two IDs each reached half.
  // TOO_FEW: group frames heard, but not enough. NOTHING: none heard.
  Outcome outcome() const;
  // The leading ID, its group frame count and the groups heard from it (bits
  // 01..08, FF as all four). Valid when outcome() is ONE_REMOTE.
  void best(uint8_t id[2], int *frames, uint8_t *groups) const;

  int groupFrames() const { return groupFrames_; }
  // Frames with an ID that weren't group commands, e.g. a red-mode press
  // (`ID ID 01 00 80`): useful for telling the user to switch to green mode.
  int otherFrames() const { return otherFrames_; }

 private:
  struct Entry {
    uint8_t id[2];
    int frames;
    uint8_t groups;
  };
  Entry ids_[MAX_IDS];
  int n_ = 0, groupFrames_ = 0, otherFrames_ = 0;
  int leader(int *second) const;
};

// True for a Platinum group-command payload, as described above.
bool isGroupCommand(const uint8_t p[5]);

}  // namespace bridge
