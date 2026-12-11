// SPDX-License-Identifier: GPL-2.0-or-later
// Checking UTF-8, so text from outside (a Wi-Fi network's name can be any
// bytes) can't make the bridge's JSON invalid: web.cpp's esc() sends a byte
// that doesn't start a valid sequence as U+FFFD.
#pragma once
#include <stddef.h>

namespace bridge {

// Length (2 to 4) of the valid multi-byte UTF-8 sequence starting at s[i], or
// 0 if none starts there: a stray continuation byte, a byte never used in
// UTF-8 (C0, C1, F5 to FF), a sequence cut off by the end of s, an overlong
// form, a UTF-16 surrogate (U+D800 to U+DFFF), or a code point past U+10FFFF.
// For a byte below 0x80 (ASCII) it returns 0 too: callers handle those first.
int utf8SeqLen(const char *s, size_t len, size_t i);

}  // namespace bridge
