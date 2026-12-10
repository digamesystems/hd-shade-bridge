// SPDX-License-Identifier: GPL-2.0-or-later
#include "shadegroups.h"
#include <Preferences.h>

namespace shadegroups {

static Preferences prefs;
static bridge::ShadeType types[4];
static String names[4];

static String key(char k, int g) { return String(k) + String(g); }  // "t1", "n3"

// Up to 0.5.8 the types were compiled in, for John's house. A board that ran
// one of those (its presets are already in flash) keeps them, so its page
// doesn't change; a new board starts with every group mixed.
static const bridge::ShadeType OLD_TYPES[4] = {bridge::TOP_DOWN, bridge::BOTTOM_UP, bridge::TOP_DOWN,
                                               bridge::BOTTOM_UP};

void begin() {
  prefs.begin("groups", false);
  if (!prefs.isKey("t1")) {
    Preferences old;
    old.begin("presets", false);
    bool upgraded = old.isKey("v1");
    old.end();
    for (int g = 1; g <= 4; g++)
      prefs.putUChar(key('t', g).c_str(), upgraded ? OLD_TYPES[g - 1] : bridge::MIXED);
    Serial.printf("Groups: %s\n", upgraded ? "kept the types this board had before (see 'groups')"
                                           : "all mixed; set each with 'group <n> type ...'");
  }
  for (int g = 1; g <= 4; g++) {
    types[g - 1] = bridge::shadeTypeFromByte(prefs.getUChar(key('t', g).c_str(), bridge::MIXED));
    String k = key('n', g);
    names[g - 1] = prefs.isKey(k.c_str()) ? prefs.getString(k.c_str(), "") : String();
  }
}

bridge::ShadeType type(int g) { return (g >= 1 && g <= 4) ? types[g - 1] : bridge::MIXED; }
String name(int g) { return (g >= 1 && g <= 4) ? names[g - 1] : String(); }

bool setType(int g, bridge::ShadeType t) {
  if (g < 1 || g > 4) return false;
  if (prefs.putUChar(key('t', g).c_str(), t) != 1) return false;
  types[g - 1] = t;
  return true;
}

bool setName(int g, const String &raw) {
  char n[bridge::GROUP_NAME_MAX + 1];
  if (g < 1 || g > 4 || !bridge::normalizeGroupName(raw.c_str(), n)) return false;
  String k = key('n', g);
  if (!n[0]) prefs.remove(k.c_str());
  else if (prefs.putString(k.c_str(), n) != strlen(n)) return false;
  names[g - 1] = n;
  return true;
}

}  // namespace shadegroups
