# HD Shade Bridge

An ESP32 that serves a phone-friendly web page for Hunter Douglas **Platinum** shades on the home network: drag a shade's rail to set its position, run and save presets. A companion to [HD_Remote_Clone](https://github.com/digamesystems/HD_Remote_Clone) (local checkout not assumed; read it through `gh`), and may move into it. It sends through an nRF24 when one is fitted and a remote ID is present (live on HD_Remote_Clone's handheld since 2026-11-26); otherwise, or after `radio off`, it's a **dry run**: every command goes through the real send queue with the real frames and timings, but frames are printed on serial instead.

This file holds rules and stable facts only. Status, plans and results live in the docs (see **Where things live**); record new findings there, not here.

## Working conventions
- **Shorthand commands** (as in HD_Remote_Clone; letters combine, e.g. "cp", "dcp", run in the order d → c → p):
  - **"d"**: deploy. **First run the RF check** (see **RF protocol**): if anything differs from HD_Remote_Clone, stop, report it, and don't upload. Then close any serial monitor (below), `pio run -t upload` (builds first; a failed build uploads nothing), then reopen the monitor in its own window: `Start-Process pio -ArgumentList 'device','monitor' -WorkingDirectory <repo>`. Then check the board over HTTP (below).
  - **"c"**: commit all current changes with a descriptive message. Run `pio run` first and halt if it fails: never commit a broken build. The **doc scan** (below) must have been done for every commit, including one that changes only docs (John, 2026-11-27): do it now if not. If they touch `lib/` or `test/`, run "t1" too and halt if it fails (John, 2026-11-27).
  - **"t1"**: host tests, `pio test -e native` (outside the sandbox). Needs MSYS2's g++ on the PC.
  - **"p"**: push to `origin/main` (**public** repo digamesystems/hd-shade-bridge). No CI yet. **Before pushing, check attributions to others** (John, 2026-12-09) in everything the push adds or changes (docs, code comments, commit messages): each use of someone else's work or findings names them and its source, e.g. spitcool (see **Credit spitcool**), HD_Remote_Clone, Hunter Douglas manuals and guides, borrowed code and its licence; quotations are marked as quotations with their source; nothing of theirs reads as ours. Halt and fix before pushing if one is missing, and say in the summary what was checked.
- **Serial port:** `upload_port` / `monitor_port` in `platformio.ini` (COM11). The number changes if the board is plugged into another USB port: if COM11 is missing, look for the "Silicon Labs CP210x" entry (`Get-CimInstance Win32_PnPEntity`) and ask before changing `platformio.ini`. Run every `pio` command (builds too) and any serial access **outside the Bash sandbox**: inside it the port reads as missing.
- **Build folder, Dropbox and Defender:** the repo is inside Dropbox. Builds failed at random with `ranlib`/`ar: unable to rename … File exists`, inside and outside the sandbox, worst when every library archive rebuilt (after a change to `lib/`: five tries on 2026-11-27). `.pio/` carries Dropbox's ignore marker (since 2026-11-26; `Set-Content -Path .pio -Stream com.dropbox.ignored -Value 1`; deleting `.pio/` removes it), which didn't stop it. On 2026-11-27 John added a Windows Defender exclusion for `.pio/`; three clean full builds in a row then passed with no rename errors, so Defender scanning new files was most likely the cause. If the error comes back: check both the marker and the exclusion (deleting `.pio/` may not remove the exclusion, but moving the repo would), and retry the build meanwhile.
- **Closing the serial monitor** (John, 2026-11-26): close a running `pio device monitor` whenever the serial port is needed (upload, reading the console, sending a command) without asking, and reopen it afterwards. Use exactly `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/close-monitor.ps1` from the repo root (PowerShell tool); that command is allowed in `.claude/settings.json`, and the script stops nothing but `pio device monitor` processes.
- **Checking on the board:** after flashing, exercise the change over the JSON API with `curl` (outside the sandbox) at the board's address: `wifi status` on serial prints it (`http://<hostname>.local/` also works; `shade-bridge` unless changed with `name`). In dry run this moves nothing, so it's safe. Clean up test data afterwards (e.g. delete test presets) and say what was left changed.
- **Images in the repo** (John, 2026-12-09): use the images John gives as they are; he manages any edits to them.
- **Firmware version** (John, 2026-11-26; fixes added 2026-11-27): `FW_VERSION` in `src/version.h`, `X.Y.Z`; bump the last number with each new feature or user-visible fix (0.5.0 → 0.5.1 → … → 0.5.10). A change with no visible effect (a refactor, tests) doesn't bump it. Shown at boot, in `help`, at the foot of the web page and in `/api/status`.
- **Doc scan after every change** (John, 2026-11-26; docs-only changes added 2026-11-27): whenever code changes, before calling the change done or committing it, check the docs against it and fix whatever it made stale, in the same change. Before a commit that changes only docs, scan too: one doc's update can leave another stale, and a search for the old wording only finds what you thought to look for. Read each doc against the code as it now is, not just the lines you remember touching:
  - `README.md`: Goals, Status table, the page description, Hardware, Quick start, serial command table, Web API table (routes, fields, status codes, timing), How it works (file list, queue and radio behaviour), open questions, next steps.
  - `docs/FEATURE_EXPLORATION.md`: each idea's "Built" notes and open items.
  - `CLAUDE.md`: facts, the RF check table, the "Where things live" table.
  - Code comments and help text that describe behaviour (`help` in `src/main.cpp`, file headers).
  - Every ✅ / "working" / "fixed" names its evidence (see **Nothing is called working without evidence**).
  - **Length** (John, 2026-11-27): when a `.md` file gets long enough that a fact-based summary at its top would help a new reviewer, remind John (as HD_Remote_Clone's TL;DR blocks). Don't add one without his go-ahead. `README.md` and `docs/FEATURE_EXPLORATION.md` have one (John, 2026-11-27): each scan rereads it against the doc, and a summary still right gets today's date in its "summary checked" line. Rough guide (Proposed, Claude): about 2,000 words, the size of HD_Remote_Clone's shortest TL;DR doc (`FIRMWARE.md`); `wc -w` gives it.
  In the summary, say what was checked and what was changed, or that nothing was stale.
- **Nothing is called working without evidence** (John, 2026-11-27): a feature, a bug fix, or the result of anything physical (RF sending, a shade moving, the board's behaviour) is never described as implemented, fixed or working, in docs, status tables, commit messages, memory or replies, until a test or a person's confirmation shows it. A build that compiles, a flash that succeeds, or code that looks right is not evidence.
  - Each claim names its evidence and date, e.g. "✅ working: host-tested; seen on the board in dry run (2026-11-27); confirmed by John on the shades (2026-11-27)". Until then, say what it is: "built, not yet tested", "flashed, not yet tried".
  - The doc scan checks this too: a ✅ or "working" with no named evidence is stale.
- **Decisions come only from John.** Record a project decision (docs, this file, commit messages, code comments, memory) only when John states it directly ("decided", "go with X", or an equally clear instruction). Discussion, a question, or agreeing something is reasonable is not a decision; if something looks decided, quote the wording to record and ask. Attribute ideas and decisions with name and date, e.g. "Idea (John, 2026-11-25)"; label Claude's input "Proposed (Claude)" or "Recommended (Claude)". Facts John reports are observations, recorded as reported.
- **Host-testable logic in `lib/bridgecore/`** (as HD_Remote_Clone's `lib/hdcore/`): code with no Arduino calls, with Unity tests under `test/test_native_*`. The merge rule, hostname checking, schedule timing and the "one remote heard" rule for learning are there; sun-position code goes there too, if built.
- **Test location** (John, 2026-11-27): tests that need a place on Earth use San José International Airport (SJC, about 37.36° N, 121.93° W). Never John's home coordinates: they stay in the board's flash, out of this public repo.
- **Licensing:** `GPL-2.0-or-later` (`LICENSE`), matching HD_Remote_Clone's firmware so code can move between them. Every new source file starts with `// SPDX-License-Identifier: GPL-2.0-or-later` (`#` for scripts).

## Design rules
- **The page mirrors the shades** (John, 2026-11-25): every control shows the position it sends, so the page never offers a command whose result it can't draw. That's why there are no up/down arrows and no All column. Positions shown are the last ones *sent*; the shades don't report back.
- **Nothing is sent from inside a request.** Web and serial commands add jobs to the queue (`src/txqueue.*`) and return; `loop()` steps the queue. Keep the loop non-blocking, with one exception: while a command is on air, `loop()` waits for it (up to about 1.8 s), because HD_Remote_Clone sends each command's phases back to back (see **RF protocol**).
- **Protocol facts come from HD_Remote_Clone** (`docs/RF_PROTOCOL.md`, `docs/FIRMWARE.md`): cite them, keep frame layouts and timings identical, and don't re-derive them here. A finding that changes a protocol fact belongs in that repo's docs.
- **Credit spitcool** (John, 2026-12-09): wherever our docs use findings from Christopher Spitler's [spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf) (the original Platinum RF research, including the position frames), name him and the project, cite the file and the commit read, and note its docs licence (CC-BY-SA-4.0 OR AGPL-3.0-or-later). Summarise in our own words; quoting or copying its text would bring in that licence's terms.

## RF protocol: same as HD_Remote_Clone
**Rule (John, 2026-11-26):** don't change code that affects RF protocol behaviour in any way that differs from HD_Remote_Clone. The bridge sends exactly what HD_Remote_Clone's firmware sends, the same way; a change to what goes on air starts in HD_Remote_Clone and is then copied here.

**The RF check**, run before every "d": compare against HD_Remote_Clone's current `main` (read it through `gh` or a fresh clone, never from memory), item by item:

| What | Bridge | HD_Remote_Clone |
|---|---|---|
| Air settings: 2 Mbps, address `E7E7E7` (width 3), CRC-16, auto-ack off, no retries, static 5-byte payload, PA level | `src/radio.cpp` | `src/rf_tools.cpp` `prepareWake()`, `txPa` |
| Re-applying those settings before each command | `src/radio.cpp` | `sendGroup()` / `sendPosition()` call `prepareWake()` |
| Channels 33/52/71, rotation restarting at 33 for each phase, packets back to back for the whole phase, and a command's phases back to back | `src/radio.cpp` `sendPhase()`, `src/txqueue.cpp` `poll()` | `rotateBurst()`, `sendGroup()`, `sendPosition()` |
| Frame layouts: `ID ID 20 GG A1/A2` then `21/22`; `ID ID 50 MM PP` then `32 MM PP` | `src/txqueue.cpp` | `lib/hdcore/src/hd_rf.cpp` `groupPayload()`, `positionPayload()` |
| Timings: group 300 + 330 ms; position 1490 + 300 ms; phase order | `src/txqueue.cpp` `GRP_*`, `POS*` | `src/main.cpp` `kGroupHoldMs`, `kGroupTailMs`; `hd_rf.h` `kPosPhase1Ms`, `kPosPhase2Ms` |
| Pins CE 17 / CSN 5 (VSPI), RF24 library version | `src/radio.cpp`, `platformio.ini` | `include/pins.h`, `platformio.ini` |
| Receive settings for learning a remote (same air settings, ch 33, reading pipe 0 on `E7E7E7`, in the same order) | `src/radio.cpp` `startListening()` | `src/rf_tools.cpp` `applyCommon()`, `applyRx()`, `Config` defaults |

Report the HD_Remote_Clone commit checked against, and update the "Checked against" line at the top of `src/radio.cpp`.

**Not RF protocol: queue merging** (John, 2026-11-26: keep it on). Merging chooses which commands to send (groups headed for the same position share one frame, a newer target replaces a waiting one); every frame it produces is one HD_Remote_Clone's `pos` sends the same way, e.g. `pos 0A 255`. The remote ID is one learned from a remote (`remote learn`; the bridge's own namespace `bridge`/`rid`) or else HD_Remote_Clone's (`hd`/`rid`, read-only); the learned one comes first (John, 2026-12-09). Neither is ever printed or served. Learning only listens, so it doesn't change what goes on air, but its receive settings are copied from HD_Remote_Clone and checked like the rest.

## Shades (stable facts)
- Every shade has **one moving rail** (John, 2026-11-25). **Top-down**: fabric from the top of the window down to the rail. **Bottom-up**: fabric from the bottom up to the rail.
- Groups 1 and 3 are top-down, 2 and 4 bottom-up; `GROUP_TYPE` in `src/web.cpp` is the source of truth.
- A position is the **rail's height**, 0 at the bottom to 255 at the top, on both types: bottom-up confirmed by HD_Remote_Clone's test (group 4, 2026-11-18), top-down from this bridge (groups 1 and 3, John, 2026-11-26). The page's drawing is right for both.

## Safety (frames have really been sent since 2026-11-26)
- **Remote IDs are private:** never commit one (the repo is public). Redact as `xx xx` / `yy yy`, as HD_Remote_Clone does.
- Any transmit path keeps HD_Remote_Clone's **5 s cap** on a single send; never Master Reset an original remote.
- The page has no login by default (`web pass` sets one, over plain HTTP), and form posts aren't checked for where they came from. The bridge moves real shades now, so this is overdue; John put the form-post fix off until later (2026-11-27). Anything that changes the remote ID (learning) stays off the page until it's done (John, 2026-12-09).

## Where things live
| Topic | File |
|---|---|
| Status, page, serial commands, Web API, open questions, next steps | `README.md` |
| Ideas being explored, and what's built of them | `docs/FEATURE_EXPLORATION.md` |
| Send queue, presets in flash | `src/txqueue.*` |
| The merge rule, hostname checking, schedule timing, "one remote heard" (host-tested) | `lib/bridgecore/src/`, `test/test_native_*/` |
| Learning a remote's ID over serial (Clone ID; not `learn.h`: that's the library's) | `src/remote.*` |
| nRF24 sending and listening, which remote ID is used | `src/radio.*` |
| HTTP routes, login, shade types | `src/web.*` |
| The page (HTML/CSS/JS in one string) | `src/page.h` |
| Serial console, setup, loop | `src/main.cpp` |
| Wi-Fi, saved settings, hostname, mDNS | `src/net.*` |
| Preset schedules, time zone, NTP clock (not `sched.h`: that's a system header) | `src/schedules.*` |
| RF protocol, frame timings, shade tests | HD_Remote_Clone `docs/RF_PROTOCOL.md`, `docs/FIRMWARE.md` |
