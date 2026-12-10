// SPDX-License-Identifier: GPL-2.0-or-later
// Each group's shade type and name, kept in flash and set over serial
// (`groups`, `group <n> type ...`, `group <n> name ...`). The rules for both
// are in lib/bridgecore/src/groups.h. (Not "groups.h": that's bridgecore's.)
#pragma once
#include <Arduino.h>
#include <groups.h>

namespace shadegroups {

// Call before txq::beginPresets(): it tells a board that ran older firmware
// (presets already in flash) from a new one.
void begin();

bridge::ShadeType type(int g);  // g = 1..4
String name(int g);             // "" if none
bool setType(int g, bridge::ShadeType t);
// False if the name breaks bridge::normalizeGroupName's rules or the flash
// write fails. An empty name clears it.
bool setName(int g, const String &name);

}  // namespace shadegroups
