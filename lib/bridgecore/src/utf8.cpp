// SPDX-License-Identifier: GPL-2.0-or-later
#include "utf8.h"
#include <stdint.h>

namespace bridge {

int utf8SeqLen(const char *s, size_t len, size_t i) {
  if (i >= len) return 0;
  uint8_t c = (uint8_t)s[i];
  int n = (c >= 0xC2 && c <= 0xDF) ? 2 : (c >= 0xE0 && c <= 0xEF) ? 3 : (c >= 0xF0 && c <= 0xF4) ? 4 : 0;
  if (n == 0 || len - i < (size_t)n) return 0;
  for (int k = 1; k < n; k++)
    if (((uint8_t)s[i + k] & 0xC0) != 0x80) return 0;
  uint8_t c1 = (uint8_t)s[i + 1];
  if (c == 0xE0 && c1 < 0xA0) return 0;  // overlong
  if (c == 0xED && c1 > 0x9F) return 0;  // UTF-16 surrogates
  if (c == 0xF0 && c1 < 0x90) return 0;  // overlong
  if (c == 0xF4 && c1 > 0x8F) return 0;  // past U+10FFFF
  return n;
}

}  // namespace bridge
