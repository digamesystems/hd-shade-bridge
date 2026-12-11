// SPDX-License-Identifier: GPL-2.0-or-later
// Host tests (`pio test -e native`): which byte sequences count as valid
// UTF-8, lib/bridgecore/utf8.*. web.cpp's esc() sends anything else as U+FFFD.
#include <string.h>
#include <unity.h>

#include "utf8.h"

using namespace bridge;

void setUp() {}
void tearDown() {}

static int len0(const char *s) { return utf8SeqLen(s, strlen(s), 0); }

void test_valid_sequences() {
  TEST_ASSERT_EQUAL(2, len0("\xC3\xA9"));          // é U+00E9
  TEST_ASSERT_EQUAL(2, len0("\xC2\x80"));          // U+0080, the lowest 2-byte
  TEST_ASSERT_EQUAL(2, len0("\xDF\xBF"));          // U+07FF
  TEST_ASSERT_EQUAL(3, len0("\xE0\xA0\x80"));      // U+0800, the lowest 3-byte
  TEST_ASSERT_EQUAL(3, len0("\xE2\x82\xAC"));      // € U+20AC
  TEST_ASSERT_EQUAL(3, len0("\xED\x9F\xBF"));      // U+D7FF, just below the surrogates
  TEST_ASSERT_EQUAL(3, len0("\xEF\xBF\xBD"));      // U+FFFD
  TEST_ASSERT_EQUAL(4, len0("\xF0\x90\x80\x80"));  // U+10000, the lowest 4-byte
  TEST_ASSERT_EQUAL(4, len0("\xF0\x9F\x98\x80"));  // an emoji, U+1F600
  TEST_ASSERT_EQUAL(4, len0("\xF4\x8F\xBF\xBF"));  // U+10FFFF, the highest
}

void test_ascii_and_continuation_bytes_start_nothing() {
  TEST_ASSERT_EQUAL(0, len0("A"));
  TEST_ASSERT_EQUAL(0, len0("\x80"));
  TEST_ASSERT_EQUAL(0, len0("\xBF\x80"));
}

void test_bytes_never_used_in_utf8() {
  TEST_ASSERT_EQUAL(0, len0("\xC0\x80"));  // C0, C1: always overlong
  TEST_ASSERT_EQUAL(0, len0("\xC1\xBF"));
  // F5 to FF can't start a sequence, whatever follows.
  for (int c = 0xF5; c <= 0xFF; c++) {
    char s[5] = {(char)c, '\x80', '\x80', '\x80', 0};
    TEST_ASSERT_EQUAL_MESSAGE(0, utf8SeqLen(s, 4, 0), "F5..FF lead byte");
  }
}

void test_overlong_surrogate_and_too_high() {
  TEST_ASSERT_EQUAL(0, len0("\xE0\x9F\xBF"));      // overlong 3-byte
  TEST_ASSERT_EQUAL(0, len0("\xF0\x8F\xBF\xBF"));  // overlong 4-byte
  TEST_ASSERT_EQUAL(0, len0("\xED\xA0\x80"));      // U+D800, a surrogate
  TEST_ASSERT_EQUAL(0, len0("\xED\xBF\xBF"));      // U+DFFF
  TEST_ASSERT_EQUAL(0, len0("\xF4\x90\x80\x80"));  // U+110000
}

void test_cut_off_or_broken() {
  TEST_ASSERT_EQUAL(0, len0("\xC3"));              // ends after the lead byte
  TEST_ASSERT_EQUAL(0, len0("\xE2\x82"));          // one byte short
  TEST_ASSERT_EQUAL(0, len0("\xF0\x9F\x98"));      // one byte short
  TEST_ASSERT_EQUAL(0, len0("\xC3" "A"));          // ASCII where a continuation belongs
  TEST_ASSERT_EQUAL(0, len0("\xE2\x82" "A"));
  // len, not the terminator, sets the end.
  TEST_ASSERT_EQUAL(0, utf8SeqLen("\xE2\x82\xAC", 2, 0));
}

void test_position_in_string() {
  const char *s = "Caf\xC3\xA9";
  TEST_ASSERT_EQUAL(0, utf8SeqLen(s, 5, 2));  // 'f'
  TEST_ASSERT_EQUAL(2, utf8SeqLen(s, 5, 3));
  TEST_ASSERT_EQUAL(0, utf8SeqLen(s, 5, 4));  // the continuation byte
  TEST_ASSERT_EQUAL(0, utf8SeqLen(s, 5, 5));  // past the end
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_valid_sequences);
  RUN_TEST(test_ascii_and_continuation_bytes_start_nothing);
  RUN_TEST(test_bytes_never_used_in_utf8);
  RUN_TEST(test_overlong_surrogate_and_too_high);
  RUN_TEST(test_cut_off_or_broken);
  RUN_TEST(test_position_in_string);
  return UNITY_END();
}
