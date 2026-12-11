# Changelog

Firmware versions, newest first. The version is `FW_VERSION` in [src/version.h](src/version.h), shown on serial and in the page's footer; the last number goes up with each new feature or user-visible fix. Each entry names its evidence and date, as [TESTING.md](TESTING.md#what-counts-as-evidence) asks; "built, not yet tried" means no test on the board yet.

## 0.5.12 (2026-12-10)

From a code review in claude.ai (Claude, 2026-12-10), checked against the code.

- A schedule's preset name is trimmed as the preset's is, so deleting `"Bedtime "` over the API no longer leaves Bedtime's schedule behind.
- A schedule due while learning a remote (`remote learn`) is skipped, as a missed schedule is; before, it went out when listening ended.
- Text that isn't valid UTF-8 (a Wi-Fi network's name can be any bytes) goes out as U+FFFD, so it can't make `/api/status` unreadable.
- Running an unknown preset answers `404`, as documented (it was `400`).
- The build checks every phase's duration against HD_Remote_Clone's 5 s cap on a single send. Nothing on air changes.

Evidence: firmware builds; host tests 60/60, 6 of them new for UTF-8 (2026-12-10). Flashed on the breadboard (2026-12-10): `/api/status` reports 0.5.12 and parses as JSON; running, and scheduling, an unknown preset both answer `404`; the board test passed (21 checks). Not yet tried on the board: a network name with bytes that aren't UTF-8, the trimmed schedule names, and a schedule falling due while learning a remote.

## 0.5.11 (2026-12-10)

- **Update** on each preset's edit card stores the positions last sent to its groups, keeping its name, schedule and place (John, 2026-12-10: "build A").

Evidence: rendered in headless Edge against a mock API; confirmed working on the breadboard by John (2026-12-10).

## 0.5.10 (2026-12-10)

- A new board's three example presets come with paused times (Waketime 6:00 AM, Sunset 6:00 PM, Bedtime 10:00 PM), so nothing moves on its own (John, 2026-12-10). A paused time shows faintly ("6:00 AM, paused"); serial and the log say "paused".

Evidence: paused display rendered against a mock API; on the breadboard (2026-12-10) the update left presets and schedules alone, and pausing over the API showed "paused"; on the board's page a paused time "looks nice" (John, 2026-12-10). A fresh board, where the example times are added, not yet tried (deferred by John).

## 0.5.9 (2026-12-10)

- Each group's type (top-down, bottom-up or mixed) and name are set over serial and kept in flash, instead of being compiled in for one house. A mixed group is drawn as its rail only. A new board starts all mixed (John, 2026-12-10).

Evidence: type and name rules host-tested (9 tests); page rendered in headless Edge against a mock API, a name holding `<b>`, `&` and quotes shown as text; on the breadboard (2026-12-10) the update kept the old types, names and types set over serial showed in `/api/groups` and survived a reboot, bad input was refused, and the board test passed (21 checks). On the board's page, a mixed group and names look right (John, 2026-12-10). A fresh board starting all mixed not yet tried (deferred by John).

## 0.5.8 (2026-12-09)

- Other websites are blocked: every request must name the bridge's own IP or hostname, and every `POST` must carry `X-Shade-Bridge: 1` (John, 2026-12-09: build it). The login stays optional; the page footer says "no login set".
- New board test, `scripts/t2_web.py`.

Evidence: Host rule host-tested (6 tests); on 0.5.7 the board test found all 11 gaps it looks for, on 0.5.8 it passed 23/23 on the handheld, login checks included with a temporary password (2026-12-09). The page used after the change: confirmed by John (2026-12-09). On HD_Remote_Clone's old breadboard with its IR parts removed (an ESP32 dev board on a screw-terminal breakout, the nRF24 on jumpers, no 10 µF capacitor), sending works fine, as reported by John (2026-12-10).

## 0.5.7 (2026-12-09)

- The ID heard by `remote learn` is no longer printed (John, 2026-12-09).

Evidence: flashed (2026-12-09); result not yet seen (it needs a learn).

## 0.5.6 (2026-12-09)

- `remote learn` / `save` / `cancel` / `forget`: learn a paired remote's ID by listening, over serial only, kept in the bridge's own flash and used ahead of the ID borrowed from HD_Remote_Clone (John, 2026-12-09). For John's check, this version printed the ID heard.

Evidence: the "one remote heard" rule host-tested (12 tests); learning confirmed working on the handheld by John (2026-12-09: "It works").

## 0.5.5 (2026-11-27)

- The time-zone banner no longer stays up after the zone is set (found by John).

Evidence: checked in a headless-browser render with and without a zone (2026-11-27).

## 0.5.4 (2026-11-27)

- Clock-time schedules: any preset can run at one time a day, on or off, with NTP and a time zone set from the page in one tap (John, 2026-11-27).

Evidence: firing rule host-tested (10 tests); on the handheld over the API in dry run (2026-11-27) the clock matched the PC's, a preset fired in its minute, schedules and zone survived a reboot, and nothing fired after a reboot inside a schedule's minute. The page's controls confirmed by John on PC and phone (2026-11-27).

## 0.5.3 (2026-11-27)

- The network name is set over serial (`name`) and kept in flash.

Evidence: name rule host-tested (6 tests); on the handheld (2026-11-27) set to `shade-test`, rebooted, found as `shade-test.local` while `shade-bridge.local` was gone, then set back. Confirmed working by John (2026-11-27). The router (DHCP) side not checked.

## 0.5.2 (2026-11-27)

- Drags snap to whole percentages, so shades that read the same % get the same position and share a frame.
- The merge rule moved to `lib/bridgecore` with host tests; behaviour unchanged.

Evidence: merge rule host-tested (11 tests); merging seen on the handheld in dry run, as the tests predict (2026-11-27); merging live from a preset saved on the page, and a re-saved preset of two groups at the same % "works as expected" (John, 2026-11-27).

## 0.5.0 and 0.5.1 (2026-11-26)

- Sends over an nRF24 exactly as HD_Remote_Clone does (checked against its `30e0c3f`), with the remote ID HD_Remote_Clone's firmware stored on the board; otherwise a dry run. `radio on|off`.
- The firmware version and radio state in the page's footer (0.5.1).

Evidence: on HD_Remote_Clone's handheld, Bedtime and a preset saved from the page (Afternoon Sun), alternated 5 times each, with no misses (John, 2026-11-26); 10 preset runs in a row arrived with Wi-Fi on channel 11 (2026-11-26). Wi-Fi reconnected after every flash and reboot, and after a move to a phone charger (John, 2026-11-26).

## 0.4.0 (2026-11-25)

- Waiting positions headed for the same target share one frame, and a newer target for a group replaces a waiting one (John's idea, 2026-11-25).

Evidence: checked on the board in dry run (2026-11-25). The README marked the queue working on 2026-11-26, before the host tests and live checks of 0.5.2 existed; corrected then.

## 0.3.0-dryrun (2026-11-25)

- The page: drag-only group columns, no up/down arrows. Presets kept in flash: save from the page's positions, delete, run.

Evidence: save, replace, delete, error cases and survival across a reboot checked over the API on the board (2026-11-25); saved and run from the page by John (2026-11-26).

## 0.2.0-dryrun (2026-11-25)

- First prototype: Wi-Fi set up over serial and kept in flash, a send queue with HD_Remote_Clone's timings, the web page and JSON API, optional login. Frames printed on serial, not sent.

Evidence: Wi-Fi set up by John on the dev module and the handheld; reconnections checked over the API from 2026-11-25. The page used from a phone and a desktop browser (2026-11-26).
