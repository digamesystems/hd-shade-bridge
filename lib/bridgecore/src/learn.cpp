// SPDX-License-Identifier: GPL-2.0-or-later
#include "learn.h"

namespace bridge {

bool isGroupCommand(const uint8_t p[5]) {
  if (p[2] != 0x20) return false;
  uint8_t g = p[3];
  if (!(g == 0x01 || g == 0x02 || g == 0x04 || g == 0x08 || g == 0xFF)) return false;
  uint8_t a = p[4];
  return (a >= 0xA1 && a <= 0xA4) || (a >= 0x21 && a <= 0x24);
}

void LearnTally::reset() { n_ = groupFrames_ = otherFrames_ = 0; }

bool LearnTally::feed(const uint8_t p[5]) {
  if (!isGroupCommand(p)) {
    otherFrames_++;
    return false;
  }
  groupFrames_++;
  for (int i = 0; i < n_; i++) {
    if (ids_[i].id[0] == p[0] && ids_[i].id[1] == p[1]) {
      ids_[i].frames++;
      ids_[i].groups |= p[3] == 0xFF ? 0x0F : p[3];
      return true;
    }
  }
  if (n_ < MAX_IDS) {
    Entry &e = ids_[n_++];
    e.id[0] = p[0];
    e.id[1] = p[1];
    e.frames = 1;
    e.groups = p[3] == 0xFF ? 0x0F : p[3];
  }
  return true;
}

int LearnTally::leader(int *second) const {
  int best = -1;
  *second = 0;
  for (int i = 0; i < n_; i++) {
    if (best < 0 || ids_[i].frames > ids_[best].frames) {
      if (best >= 0 && ids_[best].frames > *second) *second = ids_[best].frames;
      best = i;
    } else if (ids_[i].frames > *second) {
      *second = ids_[i].frames;
    }
  }
  return best;
}

LearnTally::Outcome LearnTally::outcome() const {
  int second;
  int b = leader(&second);
  if (b < 0) return NOTHING;
  if (second >= MIN_FRAMES / 2) return TWO_REMOTES;
  if (ids_[b].frames < MIN_FRAMES) return TOO_FEW;
  return ONE_REMOTE;
}

void LearnTally::best(uint8_t id[2], int *frames, uint8_t *groups) const {
  int second;
  int b = leader(&second);
  if (b < 0) {
    id[0] = id[1] = 0;
    *frames = 0;
    *groups = 0;
    return;
  }
  id[0] = ids_[b].id[0];
  id[1] = ids_[b].id[1];
  *frames = ids_[b].frames;
  *groups = ids_[b].groups;
}

}  // namespace bridge
