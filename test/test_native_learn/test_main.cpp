// SPDX-License-Identifier: GPL-2.0-or-later
// Host tests (`pio test -e native`): Clone ID's "one remote heard?" rule,
// lib/bridgecore/learn.*. The IDs here are made up.
#include <unity.h>

#include "learn.h"

using namespace bridge;

void setUp() {}
void tearDown() {}

static void feedN(LearnTally &t, uint8_t a, uint8_t b, uint8_t group, uint8_t action, int n) {
  const uint8_t p[5] = {a, b, 0x20, group, action};
  for (int i = 0; i < n; i++) t.feed(p);
}

void test_group_command_frames() {
  const uint8_t up[5] = {0x12, 0x34, 0x20, 0x02, 0xA1};
  const uint8_t tail[5] = {0x12, 0x34, 0x20, 0x02, 0x21};
  const uint8_t slider_b[5] = {0x12, 0x34, 0x20, 0x08, 0xA4};
  const uint8_t all[5] = {0x12, 0x34, 0x20, 0xFF, 0xA2};
  TEST_ASSERT_TRUE(isGroupCommand(up));
  TEST_ASSERT_TRUE(isGroupCommand(tail));
  TEST_ASSERT_TRUE(isGroupCommand(slider_b));
  TEST_ASSERT_TRUE(isGroupCommand(all));
}

void test_other_frames_are_not_group_commands() {
  const uint8_t wake[5] = {0x12, 0x34, 0x01, 0x00, 0x80};      // red-mode press
  const uint8_t setup[5] = {0x12, 0x34, 0x30, 0x08, 0x80};     // pairing add
  const uint8_t position[5] = {0x12, 0x34, 0x50, 0x0A, 0xFF};  // position phase 1
  const uint8_t two_groups[5] = {0x12, 0x34, 0x20, 0x03, 0xA1};
  const uint8_t odd_action[5] = {0x12, 0x34, 0x20, 0x01, 0x80};
  TEST_ASSERT_FALSE(isGroupCommand(wake));
  TEST_ASSERT_FALSE(isGroupCommand(setup));
  TEST_ASSERT_FALSE(isGroupCommand(position));
  TEST_ASSERT_FALSE(isGroupCommand(two_groups));
  TEST_ASSERT_FALSE(isGroupCommand(odd_action));
}

void test_nothing_heard() {
  LearnTally t;
  t.reset();
  TEST_ASSERT_EQUAL(LearnTally::NOTHING, t.outcome());
}

void test_one_press_from_one_remote() {
  LearnTally t;
  t.reset();
  feedN(t, 0x12, 0x34, 0x02, 0xA1, 30);
  feedN(t, 0x12, 0x34, 0x02, 0x21, 10);
  TEST_ASSERT_EQUAL(LearnTally::ONE_REMOTE, t.outcome());
  uint8_t id[2], groups;
  int frames;
  t.best(id, &frames, &groups);
  TEST_ASSERT_EQUAL_HEX8(0x12, id[0]);
  TEST_ASSERT_EQUAL_HEX8(0x34, id[1]);
  TEST_ASSERT_EQUAL(40, frames);
  TEST_ASSERT_EQUAL_HEX8(0x02, groups);
}

void test_groups_heard_combine() {
  LearnTally t;
  t.reset();
  feedN(t, 0x12, 0x34, 0x02, 0xA1, 12);
  feedN(t, 0x12, 0x34, 0x08, 0xA2, 12);
  uint8_t id[2], groups;
  int frames;
  t.best(id, &frames, &groups);
  TEST_ASSERT_EQUAL_HEX8(0x0A, groups);
  feedN(t, 0x12, 0x34, 0xFF, 0xA1, 3);  // All counts as all four
  t.best(id, &frames, &groups);
  TEST_ASSERT_EQUAL_HEX8(0x0F, groups);
}

void test_too_few_frames() {
  LearnTally t;
  t.reset();
  feedN(t, 0x12, 0x34, 0x01, 0xA1, LearnTally::MIN_FRAMES - 1);
  TEST_ASSERT_EQUAL(LearnTally::TOO_FEW, t.outcome());
  feedN(t, 0x12, 0x34, 0x01, 0xA1, 1);
  TEST_ASSERT_EQUAL(LearnTally::ONE_REMOTE, t.outcome());
}

void test_two_remotes() {
  LearnTally t;
  t.reset();
  feedN(t, 0x12, 0x34, 0x01, 0xA1, 40);
  feedN(t, 0xAB, 0xCD, 0x04, 0xA2, LearnTally::MIN_FRAMES / 2);
  TEST_ASSERT_EQUAL(LearnTally::TWO_REMOTES, t.outcome());
}

void test_a_stray_frame_from_another_id_is_tolerated() {
  LearnTally t;
  t.reset();
  feedN(t, 0x12, 0x34, 0x01, 0xA1, 40);
  feedN(t, 0xAB, 0xCD, 0x04, 0xA2, LearnTally::MIN_FRAMES / 2 - 1);
  TEST_ASSERT_EQUAL(LearnTally::ONE_REMOTE, t.outcome());
  uint8_t id[2], groups;
  int frames;
  t.best(id, &frames, &groups);
  TEST_ASSERT_EQUAL_HEX8(0x12, id[0]);
}

void test_the_leader_wins_whichever_came_first() {
  LearnTally t;
  t.reset();
  feedN(t, 0xAB, 0xCD, 0x04, 0xA2, 3);
  feedN(t, 0x12, 0x34, 0x01, 0xA1, 40);
  uint8_t id[2], groups;
  int frames;
  t.best(id, &frames, &groups);
  TEST_ASSERT_EQUAL_HEX8(0x12, id[0]);
  TEST_ASSERT_EQUAL(LearnTally::ONE_REMOTE, t.outcome());
}

void test_red_mode_presses_are_counted_apart() {
  LearnTally t;
  t.reset();
  const uint8_t wake[5] = {0x12, 0x34, 0x01, 0x00, 0x80};
  for (int i = 0; i < 50; i++) TEST_ASSERT_FALSE(t.feed(wake));
  TEST_ASSERT_EQUAL(LearnTally::NOTHING, t.outcome());
  TEST_ASSERT_EQUAL(50, t.otherFrames());
  TEST_ASSERT_EQUAL(0, t.groupFrames());
}

void test_more_ids_than_tracked() {
  LearnTally t;
  t.reset();
  // One frame each from more IDs than the table holds: the extra IDs are
  // counted as group frames but not tracked, and nothing is accepted.
  for (int i = 0; i < LearnTally::MAX_IDS + 3; i++) feedN(t, 0x50, (uint8_t)i, 0x01, 0xA1, 1);
  TEST_ASSERT_EQUAL(LearnTally::MAX_IDS + 3, t.groupFrames());
  TEST_ASSERT_EQUAL(LearnTally::TOO_FEW, t.outcome());
}

void test_reset_clears() {
  LearnTally t;
  t.reset();
  feedN(t, 0x12, 0x34, 0x01, 0xA1, 40);
  t.reset();
  TEST_ASSERT_EQUAL(LearnTally::NOTHING, t.outcome());
  TEST_ASSERT_EQUAL(0, t.groupFrames());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_group_command_frames);
  RUN_TEST(test_other_frames_are_not_group_commands);
  RUN_TEST(test_nothing_heard);
  RUN_TEST(test_one_press_from_one_remote);
  RUN_TEST(test_groups_heard_combine);
  RUN_TEST(test_too_few_frames);
  RUN_TEST(test_two_remotes);
  RUN_TEST(test_a_stray_frame_from_another_id_is_tolerated);
  RUN_TEST(test_the_leader_wins_whichever_came_first);
  RUN_TEST(test_red_mode_presses_are_counted_apart);
  RUN_TEST(test_more_ids_than_tracked);
  RUN_TEST(test_reset_clears);
  return UNITY_END();
}
