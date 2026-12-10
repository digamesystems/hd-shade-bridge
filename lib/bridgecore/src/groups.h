// SPDX-License-Identifier: GPL-2.0-or-later
// A shade group's settings, set over serial (`group <n> type|name ...`):
// its type, which only changes how the page draws it, and an optional name.
//
// A position is the rail's height on every shade (0 bottom, 255 top), so the
// type never changes what is sent. A group may hold both types: nothing in
// the protocol stops it (John, 2026-12-10). Such a group is "mixed", and the
// page draws only its rail, which is true for every shade in it. A board with
// no types set treats every group as mixed.
#pragma once
#include <stddef.h>

namespace bridge {

enum ShadeType : unsigned char { MIXED = 0, TOP_DOWN = 1, BOTTOM_UP = 2 };

// "mixed", "top-down", "bottom-up": the names on serial and in /api/groups.
const char *shadeTypeName(ShadeType t);

// Accepts the names above in any case, and "td" / "bu". False if unknown.
bool parseShadeType(const char *in, ShadeType *out);

// A stored type byte back to a type; anything unknown reads as MIXED.
ShadeType shadeTypeFromByte(unsigned char b);

static const size_t GROUP_NAME_MAX = 24;

// Trims spaces at both ends and writes the name to out (at least
// GROUP_NAME_MAX + 1 bytes). Empty is allowed (no name). False, with out
// empty, if it is too long or holds anything but printable ASCII.
bool normalizeGroupName(const char *in, char *out);

}  // namespace bridge
