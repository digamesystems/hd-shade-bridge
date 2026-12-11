// SPDX-License-Identifier: GPL-2.0-or-later
#include "web.h"
#include <WebServer.h>
#include <WiFi.h>
#include "net.h"
#include "page.h"
#include "radio.h"
#include "schedules.h"
#include "shadegroups.h"
#include <hostcheck.h>
#include <schedule.h>
#include <utf8.h>
#include "version.h"
#include "txqueue.h"

namespace web {

static WebServer server(80);
static bool started = false;

// A JSON string body. Bytes that aren't valid UTF-8 (a Wi-Fi network's name
// can be any bytes) go out as U+FFFD, so one odd name can't make /api/status
// unreadable (bridge::utf8SeqLen, host-tested).
static String esc(const String &s) {
  String o;
  o.reserve(s.length() + 2);
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
    else if ((uint8_t)c < 0x80) o += c;
    else if (int n = bridge::utf8SeqLen(s.c_str(), s.length(), i)) { o += s.substring(i, i + n); i += n - 1; }
    else o += "\\ufffd";
  }
  return o;
}

// Every handler starts here; false means a reply has been sent.
// 1. The request must be addressed to the bridge by its IP or hostname
//    (bridge::hostAllowed), which blocks DNS rebinding.
// 2. A POST must carry "X-Shade-Bridge: 1". A page on another site can't add
//    that header without the browser first asking the bridge's permission
//    (a CORS preflight), which the bridge never grants, so other sites can't
//    send commands through a browser on the home network.
// 3. HTTP Basic auth when a web password is set ('web pass <pw>' on serial).
static const char *const REQ_HEADER = "X-Shade-Bridge";

static bool authed() {
  if (!bridge::hostAllowed(server.hostHeader().c_str(), net::hostname().c_str(),
                           WiFi.localIP().toString().c_str())) {
    server.send(403, "application/json", "{\"ok\":false,\"error\":\"Use the bridge's own address\"}");
    return false;
  }
  if (server.method() == HTTP_POST && server.header(REQ_HEADER) != "1") {
    server.send(403, "application/json", "{\"ok\":false,\"error\":\"Missing X-Shade-Bridge header\"}");
    return false;
  }
  String pw = net::webPassword();
  if (pw.isEmpty() || server.authenticate("admin", pw.c_str())) return true;
  server.requestAuthentication(BASIC_AUTH, "Shade bridge");
  return false;
}

static void reply(txq::Result r) {
  if (r == txq::OK)
    server.send(202, "application/json", "{\"ok\":true,\"queued\":" + String(txq::pending()) + "}");
  else if (r == txq::FULL)
    server.send(429, "application/json", "{\"ok\":false,\"error\":\"Queue full, try again shortly\"}");
  else
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"Bad request\"}");
}

static int parseGroup(const String &g) {  // 1..4, 0 = all, -1 = bad
  if (g.equalsIgnoreCase("all")) return 0;
  int v = g.toInt();
  return (v >= 1 && v <= 4 && g.length() == 1) ? v : -1;
}

static void handleStatus() {
  if (!authed()) return;
  String j = "{\"version\":\"" FW_VERSION "\",\"dry_run\":" + String(radio::live() ? "false" : "true") + ",\"radio\":\"" +
             radio::state() + "\",\"remote\":\"" + radio::idSource() + "\",\"remote_learned\":\"" +
             radio::learnedOn() + "\",\"login\":" + String(net::webPassword().isEmpty() ? "false" : "true") + ",\"uptime\":" + String(millis() / 1000);
  // Bridge clock (local, "HH:MM"), "" until the time is known; time zone, "" if not set.
  char hhmm[6];
  bridge::formatClock(sched::nowMinute(), hhmm);
  j += ",\"time\":\"" + String(hhmm) + "\",\"tz\":\"" + esc(sched::zone()) + "\"";
  j += ",\"wifi\":{\"ssid\":\"" + esc(WiFi.SSID()) + "\",\"rssi\":" + String(WiFi.RSSI()) +
       ",\"ch\":" + String(WiFi.channel()) + ",\"ip\":\"" + WiFi.localIP().toString() + "\",\"host\":\"" + esc(net::hostname()) + "\"}";
  j += ",\"busy\":" + String(txq::busy() ? "true" : "false");
  j += ",\"current\":\"" + esc(txq::currentLabel()) + "\"";
  j += ",\"cur_total_ms\":" + String(txq::currentTotalMs());
  j += ",\"cur_left_ms\":" + String(txq::currentLeftMs());
  j += ",\"queued\":" + String(txq::pending());
  j += ",\"waiting\":[";
  for (int i = 0; i < txq::pending(); i++) j += (i ? ",\"" : "\"") + esc(txq::pendingLabel(i)) + "\"";
  j += "]";
  j += ",\"remaining_ms\":" + String(txq::remainingMs());
  j += ",\"pos\":[";
  for (int g = 1; g <= 4; g++) j += (g > 1 ? "," : "") + String(txq::commanded(g));
  j += "],\"log\":[";
  for (int i = 0; i < txq::logCount(); i++) j += (i ? ",\"" : "\"") + esc(txq::logEntry(i)) + "\"";
  j += "]}";
  server.send(200, "application/json", j);
}

static void fail(int code, const String &msg) {
  server.send(code, "application/json", "{\"ok\":false,\"error\":\"" + esc(msg) + "\"}");
}

// [{"name":"Bedtime","steps":[[mask,pos],...],"time":"22:30","on":true}, ...]; the page shows
// positions as %. "time" is "" for a preset with no schedule.
static void handlePresets() {
  if (!authed()) return;
  String j = "[";
  for (int i = 0; i < txq::presetCount(); i++) {
    j += String(i ? "," : "") + "{\"name\":\"" + esc(txq::presetName(i)) + "\",\"steps\":[";
    for (int k = 0; k < txq::presetSteps(i); k++)
      j += String(k ? "," : "") + "[" + String(txq::presetMask(i, k)) + "," + String(txq::presetPos(i, k)) + "]";
    char hhmm[6];
    String name = txq::presetName(i);
    bridge::formatClock(sched::minuteFor(name), hhmm);
    j += "],\"time\":\"" + String(hhmm) + "\",\"on\":" + String(sched::isOn(name) ? "true" : "false") + "}";
  }
  server.send(200, "application/json", j + "]");
}

static void handlePresetSave() {
  if (!authed()) return;
  String g = server.arg("groups");  // group bits, decimal 1..15
  bool digits = g.length() >= 1 && g.length() <= 2;
  for (char c : g) digits = digits && isDigit(c);
  int mask = digits ? g.toInt() : 0;
  if (mask < 1 || mask > 15) return fail(400, "Choose at least one group");
  String err = txq::savePreset(server.arg("name"), mask, server.arg("replace") == "1");
  if (!err.isEmpty()) return fail(400, err);
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handlePresetDelete() {
  if (!authed()) return;
  String name = server.arg("name");
  if (!txq::deletePreset(name)) return fail(404, "No such preset, or the flash write failed");
  sched::forget(name);
  server.send(200, "application/json", "{\"ok\":true}");
}

// name=<preset>, time=HH:MM ("" clears it), on=1|0.
static void handlePresetSchedule() {
  if (!authed()) return;
  String name = server.arg("name"), t = server.arg("time");
  if (!txq::presetExists(name)) return fail(404, "No such preset");
  int minute = t.isEmpty() ? -1 : bridge::parseClock(t.c_str());
  if (!t.isEmpty() && minute < 0) return fail(400, "Time must be HH:MM, 00:00 to 23:59");
  if (!sched::set(name, minute, server.arg("on") != "0")) return fail(400, "Couldn't save the schedule");
  server.send(200, "application/json", "{\"ok\":true}");
}

// zone=<IANA name>, e.g. America/Los_Angeles (the page sends the phone's).
static void handleTz() {
  if (!authed()) return;
  String z = server.arg("zone");
  if (!sched::setZone(z)) return fail(400, "Unknown time zone: " + z);
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleGrp() {
  if (!authed()) return;
  int g = parseGroup(server.arg("group"));
  String d = server.arg("dir");
  if (g < 0 || (d != "up" && d != "down")) return reply(txq::BAD);
  reply(txq::group(g, d == "up"));
}

static void handlePos() {
  if (!authed()) return;
  int g = parseGroup(server.arg("group"));
  String p = server.arg("pos");
  int v = p.toInt();
  if (g < 1 || p.isEmpty() || v < 0 || v > 255 || (v == 0 && p != "0")) return reply(txq::BAD);
  reply(txq::position(1 << (g - 1), v));
}

void begin() {
  if (started) return;
  static const char *headers[] = {REQ_HEADER};
  server.collectHeaders(headers, 1);
  server.on("/", HTTP_GET, [] {
    if (!authed()) return;
    server.send_P(200, "text/html", PAGE_HTML);
  });
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/presets", HTTP_GET, handlePresets);
  server.on("/api/groups", HTTP_GET, [] {
    if (!authed()) return;
    // Type and name per group, set over serial (shadegroups.*). Positions are the
    // rail's height (0 = bottom, 255 = top) whatever the type: for a top-down
    // shade 255 is open, for a bottom-up one 0 is, and a mixed group has both.
    String j = "[";
    for (int g = 1; g <= 4; g++)
      j += String(g > 1 ? "," : "") + "{\"group\":" + String(g) + ",\"type\":\"" +
           bridge::shadeTypeName(shadegroups::type(g)) + "\",\"name\":\"" + esc(shadegroups::name(g)) + "\"}";
    server.send(200, "application/json", j + "]");
  });
  server.on("/api/grp", HTTP_POST, handleGrp);
  server.on("/api/pos", HTTP_POST, handlePos);
  server.on("/api/preset", HTTP_POST, [] {
    if (!authed()) return;
    String name = server.arg("name");
    if (!txq::presetExists(name)) return fail(404, "No such preset");
    reply(txq::preset(name));
  });
  server.on("/api/preset/save", HTTP_POST, handlePresetSave);
  server.on("/api/preset/delete", HTTP_POST, handlePresetDelete);
  server.on("/api/preset/schedule", HTTP_POST, handlePresetSchedule);
  server.on("/api/tz", HTTP_POST, handleTz);
  server.on("/api/clear", HTTP_POST, [] {
    if (!authed()) return;
    int n = txq::clearPending();
    server.send(200, "application/json", "{\"ok\":true,\"cleared\":" + String(n) + "}");
  });
  server.onNotFound([] { server.send(404, "text/plain", "Not found\n"); });
  server.begin();
  started = true;
}

void poll() {
  if (started) server.handleClient();
}

}  // namespace web
