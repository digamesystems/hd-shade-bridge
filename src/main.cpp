// SPDX-License-Identifier: GPL-2.0-or-later
// Shade bridge prototype: Wi-Fi and group setup over serial, a web page for positions,
// presets and their daily schedules, a send queue that the loop steps (it
// waits only while a command is on air), and learning a remote's ID by
// listening to it (`remote learn`). Frames go out on an nRF24 when
// one is fitted and HD_Remote_Clone has stored a remote ID on the board;
// otherwise they're printed instead (dry run).
//
// Serial console, 115200 baud. Type 'help'.

#include <Arduino.h>
#include "net.h"
#include "radio.h"
#include "remote.h"
#include "schedules.h"
#include "shadegroups.h"
#include <schedule.h>
#include "txqueue.h"
#include "version.h"
#include "web.h"

static const char *HOSTNAME = "shade-bridge";

static String lineBuf;

static void printHelp() {
  Serial.printf(
      "Shade bridge %s (radio: %s)\n"
      "Wi-Fi:\n"
      "  wifi scan             list nearby networks\n"
      "  wifi ssid <name>      set network name\n"
      "  wifi pass [password]  set password (blank = open network)\n"
      "  wifi connect          save and connect\n"
      "  wifi status           connection info and web address\n"
      "  wifi forget           erase saved network\n"
      "  web pass [password]   web page login (user admin); blank = no login\n"
      "  name [hostname]       show or set the network name (default shade-bridge); after 'reboot'\n"
      "Groups (how the page draws and names them; nothing sent changes):\n"
      "  groups                each group's type and name\n"
      "  group <1-4> type <top-down|bottom-up|mixed>   mixed = both kinds in one group\n"
      "  group <1-4> name [text]                       up to 24 characters; blank clears\n"
      "Shades (same queue as the web page):\n"
      "  grp <1-4|all> <up|down>\n"
      "  pos <mask> <0-255>    mask in hex, group bits 01-08, e.g. 05 = groups 1+3\n"
      "  presets               list presets (saved and deleted on the web page)\n"
      "  preset <name>         run a preset; a name alone works too, e.g. bedtime\n"
      "  schedule <HH:MM|on|off|clear> <preset>   a preset's daily time; off pauses it\n"
      "  tz [zone]             show or set the time zone, e.g. America/Los_Angeles\n"
      "  queue                 what's sending and queued\n"
      "  clear                 drop queued jobs\n"
      "Radio:\n"
      "  radio [on|off]        show the radio, or turn transmitting on/off (off = dry run)\n"
      "  remote                where the remote ID comes from (the ID is never shown)\n"
      "  remote learn          listen up to 30 s for a paired remote's group command\n"
      "  remote save | cancel  keep or drop the remote just heard\n"
      "  remote forget         delete the learned ID (back to HD_Remote_Clone's, if any)\n"
      "Other: help, reboot\n",
      FW_VERSION, radio::state());
}

static void report(txq::Result r) {
  if (r == txq::FULL) Serial.println("Queue full; try again shortly.");
  else if (r == txq::BAD) Serial.println("Bad arguments. Type 'help'.");
}

static String nextWord(String &rest) {
  rest.trim();
  int sp = rest.indexOf(' ');
  String w = sp < 0 ? rest : rest.substring(0, sp);
  rest = sp < 0 ? String() : rest.substring(sp + 1);
  return w;
}

static void wifiCommand(String rest) {
  String sub = nextWord(rest);
  sub.toLowerCase();
  if (sub == "scan") net::scan();
  else if (sub == "ssid") { net::setSsid(rest); Serial.printf("SSID set to \"%s\". Now 'wifi pass', then 'wifi connect'.\n", rest.c_str()); }
  else if (sub == "pass") { net::setPass(rest); Serial.println(rest.isEmpty() ? "Password cleared (open network)." : "Password set."); }
  else if (sub == "connect") net::saveAndConnect();
  else if (sub == "status" || sub.isEmpty()) net::printStatus();
  else if (sub == "forget") net::forget();
  else Serial.println("Unknown wifi command. Type 'help'.");
}

static void printGroups() {
  for (int g = 1; g <= 4; g++) {
    String n = shadegroups::name(g);
    Serial.printf("  GRP %d  %-10s %s\n", g, bridge::shadeTypeName(shadegroups::type(g)),
                  n.isEmpty() ? "(no name)" : n.c_str());
  }
}

// group <1-4> type <t> | group <1-4> name [text]
static void groupCommand(String rest) {
  String gs = nextWord(rest), what = nextWord(rest);
  what.toLowerCase();
  int g = (gs.length() == 1) ? gs.toInt() : 0;
  if (g < 1 || g > 4 || (what != "type" && what != "name")) {
    Serial.println("Usage: group <1-4> type <top-down|bottom-up|mixed>, or group <1-4> name [text]");
    return;
  }
  if (what == "type") {
    rest.trim();
    bridge::ShadeType t;
    if (!bridge::parseShadeType(rest.c_str(), &t)) {
      Serial.println("Type is top-down, bottom-up or mixed (both kinds in one group).");
      return;
    }
    if (!shadegroups::setType(g, t)) { Serial.println("Couldn't save to flash."); return; }
  } else if (!shadegroups::setName(g, rest)) {
    Serial.printf("Not a valid name: up to %u characters, letters, digits, spaces and punctuation.\n",
                  (unsigned)bridge::GROUP_NAME_MAX);
    return;
  }
  printGroups();
  Serial.println("Reload the page to see it.");
}

static void handleCommand(String line) {
  line.trim();
  if (line.isEmpty()) return;
  String rest = line;
  String cmd = nextWord(rest);
  cmd.toLowerCase();

  if (cmd == "help" || cmd == "?") printHelp();
  else if (cmd == "wifi") wifiCommand(rest);
  else if (cmd == "groups") printGroups();
  else if (cmd == "group") groupCommand(rest);
  else if (cmd == "web") {
    String sub = nextWord(rest);
    if (!sub.equalsIgnoreCase("pass")) { Serial.println("Usage: web pass [password]"); return; }
    net::setWebPassword(rest);
    Serial.println(rest.isEmpty() ? "Web login removed: the page is open to anyone on the LAN."
                                  : "Web login set (user: admin).");
  } else if (cmd == "grp") {
    String g = nextWord(rest), d = nextWord(rest);
    d.toLowerCase();
    int gi = g.equalsIgnoreCase("all") ? 0 : g.toInt();
    if ((gi == 0 && !g.equalsIgnoreCase("all")) || (d != "up" && d != "down")) return report(txq::BAD);
    report(txq::group(gi, d == "up"));
  } else if (cmd == "pos") {
    String m = nextWord(rest), p = nextWord(rest);
    long mask = strtol(m.c_str(), nullptr, 16);
    if (m.isEmpty() || p.isEmpty() || (p.toInt() == 0 && p != "0")) return report(txq::BAD);
    report(txq::position((uint8_t)mask, p.toInt()));
  } else if (cmd == "presets") {
    if (!txq::presetCount()) Serial.println("No presets. Save one from the web page.");
    for (int i = 0; i < txq::presetCount(); i++) {
      String name = txq::presetName(i);
      char hhmm[6];
      bridge::formatClock(sched::minuteFor(name), hhmm);
      Serial.printf("  %-24s %-28s %s%s\n", name.c_str(), txq::presetSummary(i).c_str(), hhmm,
                    hhmm[0] ? (sched::isOn(name) ? " daily" : " paused") : "");
    }
  } else if (cmd == "preset") {
    rest.trim();
    if (!txq::presetExists(rest)) Serial.println("No such preset. Type 'presets' to list them.");
    else report(txq::preset(rest));
  } else if (cmd == "queue") {
    if (!txq::busy()) Serial.println("Idle.");
    else {
      Serial.printf("Sending: %s (%lu ms left); %d queued; %lu ms in all\n", txq::currentLabel().c_str(),
                    (unsigned long)txq::currentLeftMs(), txq::pending(), (unsigned long)txq::remainingMs());
      for (int i = 0; i < txq::pending(); i++) Serial.printf("  %d. %s\n", i + 1, txq::pendingLabel(i).c_str());
    }
  } else if (cmd == "clear") {
    Serial.printf("Dropped %d queued job(s).\n", txq::clearPending());
  } else if (cmd == "name") {
    rest.trim();
    if (rest.isEmpty()) {
      Serial.printf("Hostname: %s", net::hostname().c_str());
      if (net::savedHostname() != net::hostname())
        Serial.printf(" (saved: %s, from the next 'reboot')", net::savedHostname().c_str());
      Serial.println();
    } else if (!net::setHostname(rest.equalsIgnoreCase("default") ? String() : rest)) {
      Serial.println("Not a valid name: letters, digits and '-', not first or last, up to 32 characters.");
    } else {
      Serial.printf("Hostname saved: %s. It takes effect after 'reboot'.\n", net::savedHostname().c_str());
    }
  } else if (cmd == "tz") {
    rest.trim();
    if (!rest.isEmpty() && !sched::setZone(rest))
      Serial.println("Unknown time zone. US and Canadian zones and UTC, e.g. America/Los_Angeles.");
    char hhmm[6];
    bridge::formatClock(sched::nowMinute(), hhmm);
    Serial.printf("Time zone: %s; bridge time: %s\n", sched::zone().isEmpty() ? "(not set)" : sched::zone().c_str(),
                  hhmm[0] ? hhmm : "(not known yet)");
  } else if (cmd == "schedule") {
    String when = nextWord(rest);
    rest.trim();
    when.toLowerCase();
    if (!txq::presetExists(rest)) {
      Serial.println("Usage: schedule <HH:MM|on|off|clear> <preset name>");
      return;
    }
    int m = sched::minuteFor(rest), t = bridge::parseClock(when.c_str());
    bool ok;
    if (when == "clear") ok = sched::set(rest, -1, false);
    else if (when == "on" || when == "off") ok = m >= 0 && sched::set(rest, m, when == "on");
    else ok = t >= 0 && sched::set(rest, t, true);
    if (!ok) Serial.println("Not changed: a time is HH:MM, and on/off needs a time set first.");
  } else if (cmd == "radio") {
    String sub = nextWord(rest);
    sub.toLowerCase();
    if (sub == "on" || sub == "off") radio::setEnabled(sub == "on");
    else if (!sub.isEmpty()) return report(txq::BAD);
    Serial.printf("Radio: %s\n", radio::state());
  } else if (cmd == "remote") {
    String sub = nextWord(rest);
    sub.toLowerCase();
    if (sub.isEmpty()) remote::printStatus();
    else if (sub == "learn") remote::learn();
    else if (sub == "save") remote::save();
    else if (sub == "cancel") remote::cancel();
    else if (sub == "forget") {
      radio::forgetLearned();
      remote::printStatus();
    } else Serial.println("Usage: remote [learn|save|cancel|forget]");
  } else if (cmd == "reboot") {
    Serial.println("Rebooting...");
    delay(100);
    ESP.restart();
  } else if (txq::presetExists(line)) {
    report(txq::preset(line));  // a preset's name on its own
  } else {
    Serial.printf("Unknown command '%s'. Type 'help'.\n", cmd.c_str());
  }
}

// Line editor with echo and backspace, for a raw serial terminal.
static void pollSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (c == '\n' && lineBuf.isEmpty()) continue;  // LF after CR
      Serial.println();
      handleCommand(lineBuf);
      lineBuf = "";
      Serial.print("> ");
    } else if (c == '\b' || c == 0x7f) {
      if (!lineBuf.isEmpty()) {
        lineBuf.remove(lineBuf.length() - 1);
        Serial.print("\b \b");
      }
    } else if (isPrintable(c) && lineBuf.length() < 128) {
      lineBuf += c;
      String lower = lineBuf;
      lower.toLowerCase();
      bool secret = (lower.startsWith("wifi pass ") && lineBuf.length() > 10) ||
                    (lower.startsWith("web pass ") && lineBuf.length() > 9);
      Serial.print(secret ? '*' : c);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n\nShade bridge %s  -  type 'help'\n", FW_VERSION);
  shadegroups::begin();  // before the presets: see shadegroups.cpp
  bool newPresets = txq::beginPresets();
  radio::begin();
  net::begin(HOSTNAME, web::begin);
  sched::begin();
  if (newPresets) sched::addExampleTimes();  // a new board: example times, paused
  Serial.print("> ");
}

void loop() {
  pollSerial();
  net::poll();
  remote::poll();
  if (!remote::listening()) txq::poll();  // nothing is sent while listening
  sched::poll();
  web::poll();
}
