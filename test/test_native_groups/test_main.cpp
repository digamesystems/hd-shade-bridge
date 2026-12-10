// SPDX-License-Identifier: GPL-2.0-or-later
// Host tests (`pio test -e native`): group types and names, lib/bridgecore/groups.*.
#include <unity.h>

#include <initializer_list>

#include "groups.h"

using namespace bridge;

void setUp() {}
void tearDown() {}

static void type(const char *in, ShadeType expect) {
  ShadeType t = MIXED;
  TEST_ASSERT_TRUE_MESSAGE(parseShadeType(in, &t), in);
  TEST_ASSERT_EQUAL_MESSAGE(expect, t, in);
}

void test_type_names_round_trip() {
  for (ShadeType t : {MIXED, TOP_DOWN, BOTTOM_UP}) type(shadeTypeName(t), t);
  TEST_ASSERT_EQUAL_STRING("mixed", shadeTypeName(MIXED));
  TEST_ASSERT_EQUAL_STRING("top-down", shadeTypeName(TOP_DOWN));
  TEST_ASSERT_EQUAL_STRING("bottom-up", shadeTypeName(BOTTOM_UP));
}

void test_type_aliases_and_case() {
  type("TD", TOP_DOWN);
  type("bu", BOTTOM_UP);
  type("Top-Down", TOP_DOWN);
  type("MIXED", MIXED);
}

void test_type_rejects_unknown_and_leaves_out_alone() {
  ShadeType t = BOTTOM_UP;
  for (const char *in : {"", "top", "topdown", "top-down ", "mixedx", "up"}) {
    TEST_ASSERT_FALSE_MESSAGE(parseShadeType(in, &t), in);
    TEST_ASSERT_EQUAL(BOTTOM_UP, t);
  }
  TEST_ASSERT_FALSE(parseShadeType(nullptr, &t));
}

void test_stored_byte_unknown_reads_as_mixed() {
  TEST_ASSERT_EQUAL(TOP_DOWN, shadeTypeFromByte(1));
  TEST_ASSERT_EQUAL(BOTTOM_UP, shadeTypeFromByte(2));
  TEST_ASSERT_EQUAL(MIXED, shadeTypeFromByte(0));
  TEST_ASSERT_EQUAL(MIXED, shadeTypeFromByte(3));    // e.g. a later firmware's type
  TEST_ASSERT_EQUAL(MIXED, shadeTypeFromByte(0xFF));  // erased flash
}

static char out[GROUP_NAME_MAX + 1];

static void name(const char *in, const char *expect) {
  TEST_ASSERT_TRUE_MESSAGE(normalizeGroupName(in, out), in);
  TEST_ASSERT_EQUAL_STRING(expect, out);
}

void test_name_trims_and_keeps_inner_spaces() {
  name("bedroom south", "bedroom south");
  name("  Den  ", "Den");
  name("Kid's room (east) #2", "Kid's room (east) #2");
}

void test_name_empty_clears() {
  name("", "");
  name("   ", "");
}

void test_name_length_limit() {
  name("123456789012345678901234", "123456789012345678901234");      // 24
  name("  123456789012345678901234  ", "123456789012345678901234");  // 24 once trimmed
  TEST_ASSERT_FALSE(normalizeGroupName("1234567890123456789012345", out));  // 25
  TEST_ASSERT_EQUAL_STRING("", out);
}

void test_name_rejects_control_and_non_ascii() {
  TEST_ASSERT_FALSE(normalizeGroupName("den\tnorth", out));
  TEST_ASSERT_EQUAL_STRING("", out);
  TEST_ASSERT_FALSE(normalizeGroupName("caf\xc3\xa9", out));  // UTF-8 é
  TEST_ASSERT_FALSE(normalizeGroupName(nullptr, out));
}

// The page inserts names as text, so markup characters are kept as typed.
void test_name_keeps_markup_characters() { name("<b>&\"x\"", "<b>&\"x\""); }

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_type_names_round_trip);
  RUN_TEST(test_type_aliases_and_case);
  RUN_TEST(test_type_rejects_unknown_and_leaves_out_alone);
  RUN_TEST(test_stored_byte_unknown_reads_as_mixed);
  RUN_TEST(test_name_trims_and_keeps_inner_spaces);
  RUN_TEST(test_name_empty_clears);
  RUN_TEST(test_name_length_limit);
  RUN_TEST(test_name_rejects_control_and_non_ascii);
  RUN_TEST(test_name_keeps_markup_characters);
  return UNITY_END();
}
