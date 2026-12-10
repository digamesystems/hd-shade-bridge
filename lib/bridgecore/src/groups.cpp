// SPDX-License-Identifier: GPL-2.0-or-later
#include "groups.h"

#include <string.h>

namespace bridge {

const char *shadeTypeName(ShadeType t) {
  switch (t) {
    case TOP_DOWN: return "top-down";
    case BOTTOM_UP: return "bottom-up";
    default: return "mixed";
  }
}

static bool sameNoCase(const char *a, const char *b) {
  for (; *a && *b; a++, b++) {
    char x = *a, y = *b;
    if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
    if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
    if (x != y) return false;
  }
  return *a == *b;
}

bool parseShadeType(const char *in, ShadeType *out) {
  if (!in) return false;
  ShadeType t;
  if (sameNoCase(in, "mixed")) t = MIXED;
  else if (sameNoCase(in, "top-down") || sameNoCase(in, "td")) t = TOP_DOWN;
  else if (sameNoCase(in, "bottom-up") || sameNoCase(in, "bu")) t = BOTTOM_UP;
  else return false;
  *out = t;
  return true;
}

ShadeType shadeTypeFromByte(unsigned char b) {
  return (b == TOP_DOWN || b == BOTTOM_UP) ? (ShadeType)b : MIXED;
}

bool normalizeGroupName(const char *in, char *out) {
  out[0] = 0;
  if (!in) return false;
  while (*in == ' ') in++;
  size_t n = strlen(in);
  while (n > 0 && in[n - 1] == ' ') n--;
  if (n > GROUP_NAME_MAX) return false;
  for (size_t i = 0; i < n; i++)
    if (in[i] < 0x20 || in[i] > 0x7E) return false;
  memcpy(out, in, n);
  out[n] = 0;
  return true;
}

}  // namespace bridge
