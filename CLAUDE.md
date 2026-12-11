# HD Shade Bridge

An ESP32 that serves a phone-friendly web page for Hunter Douglas **Platinum** shades on the home network: drag a shade's rail to set its position, run and save presets. A companion to [HD_Remote_Clone](https://github.com/digamesystems/HD_Remote_Clone) (local checkout not assumed; read it through `gh`), and may move into it. It sends through an nRF24 when one is fitted and a remote ID is present; otherwise (or after `radio off`) it's a **dry run** that prints the frames instead.

This file holds rules and stable facts only. Status, plans and results live in the docs (see **Where things live**); record new findings there, not here.

## Working conventions
- **Shorthand commands** (as in HD_Remote_Clone; letters combine, e.g. "cp", "dcp", run in the order d → c → p):
  - **"d"**: deploy. **First run the RF check** (see **RF protocol**): if anything differs from HD_Remote_Clone, stop, report it, and don't upload. Then close any serial monitor (below), `pio run -t upload` (builds first; a failed build uploads nothing), then reopen the monitor in its own window: `Start-Process pio -ArgumentList 'device','monitor' -WorkingDirectory <repo>`. Then check the board over HTTP (below).
  - **"c"**: commit all current changes with a descriptive message. Run `pio run` first and halt if it fails: never commit a broken build. The **doc scan** (below) must have been done for every commit, docs-only ones included (John, 2026-11-27): do it now if not. If they touch `lib/` or `test/`, run "t1" too and halt if it fails (John, 2026-11-27).
  - **"t1"**: host tests, `pio test -e native` (outside the sandbox). Needs MSYS2's g++ on the PC.
  - **"t2"** (John, 2026-12-09): board tests, run from the PC against a flashed board over the network, never in CI: `python scripts/t2_web.py <board address>` (outside the sandbox; `BRIDGE_WEB_PASS` if a login is set). They must change nothing on the board and move no shade.
  - **"p"**: push to `origin/main` (**public** repo digamesystems/hd-shade-bridge). GitHub Actions runs the host tests on every push (`.github/workflows/host-tests.yml`): check the run after pushing. Before pushing, run the attribution check (see **Credit others**) on everything the push adds or changes (John, 2026-12-09); halt and fix if one is missing, and say what was checked.
- **Serial port:** `upload_port` / `monitor_port` in `platformio.ini` (COM11). The number changes if the board is plugged into another USB port: if COM11 is missing, look for the "Silicon Labs CP210x" entry (`Get-CimInstance Win32_PnPEntity`) and ask before changing `platformio.ini`. Run every `pio` command (builds too) and any serial access **outside the Bash sandbox**: inside it the port reads as missing.
- **Build errors** `ranlib`/`ar: unable to rename … File exists`: the repo is in Dropbox, and Windows Defender scanning new files was the likely cause. Check that `.pio/` still has Dropbox's ignore marker and Defender's exclusion, and retry the build.
- **Closing the serial monitor** (John, 2026-11-26): close a running `pio device monitor` whenever the serial port is needed (upload, reading the console, sending a command) without asking, and reopen it afterwards. Use exactly `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/close-monitor.ps1` from the repo root (PowerShell tool); that command is allowed in `.claude/settings.json`, and the script stops nothing but `pio device monitor` processes.
- **Checking on the board:** after flashing, exercise the change over the JSON API with `curl` (outside the sandbox) at the board's address (`wifi status` on serial prints it; `http://<hostname>.local/` also works). `POST`s need `-H 'X-Shade-Bridge: 1'`. Clean up test data afterwards and say what was left changed.
- **Images in the repo** (John, 2026-12-09): use the images John gives as they are; he manages any edits to them.
- **Firmware version** (John, 2026-11-26): `FW_VERSION` in `src/version.h`, `X.Y.Z`; bump the last number with each new feature or user-visible fix. A change with no visible effect (a refactor, tests) doesn't bump it.
- **Doc scan after every change** (John, 2026-11-26): before calling a change done or committing it, read the docs against the code as it now is and fix whatever is stale, in the same change:
  - `README.md`: every section, the summary at the top first.
  - `docs/USING.md`, `docs/FIRMWARE.md`, `docs/BUILD.md`, `TESTING.md` (suite table, test counts).
  - `CHANGELOG.md`: an entry, with its evidence, for each new version.
  - `docs/FEATURE_EXPLORATION.md`'s summary, and each `docs/features/*.md`'s "Built" notes and open items.
  - `CLAUDE.md`: facts, the RF check table, "Where things live".
  - Code comments and help text that describe behaviour (`help` in `src/main.cpp`, file headers).
  - Every ✅ / "working" / "fixed" names its evidence (see below).
  - **Length** (John, 2026-11-27): remind John when a `.md` passes about 2,000 words (`wc -w`) and has no summary at its top; don't add one without his go-ahead. A summary still right gets today's date in its "summary checked" line.
  In the summary, say what was checked and what was changed, or that nothing was stale.
- **Nothing is called working without evidence** (John, 2026-11-27): a feature, a bug fix, or the result of anything physical (RF sending, a shade moving, the board's behaviour) is never described as implemented, fixed or working, in docs, status tables, commit messages, memory or replies, until a test or a person's confirmation shows it. A build that compiles, a flash that succeeds, or code that looks right is not evidence. Each claim names its evidence and date (e.g. "host-tested; confirmed by John on the shades (2026-11-27)"); until then, say what it is: "built, not yet tested", "flashed, not yet tried".
- **Decisions come only from John.** Record a project decision (docs, this file, commit messages, code comments, memory) only when John states it directly ("decided", "go with X", or an equally clear instruction). Discussion, a question, or agreeing something is reasonable is not a decision; if something looks decided, quote the wording to record and ask. Attribute ideas and decisions with name and date, e.g. "Idea (John, 2026-11-25)"; label Claude's input "Proposed (Claude)" or "Recommended (Claude)". Facts John reports are observations, recorded as reported.
- **Host-testable logic in `lib/bridgecore/`** (as HD_Remote_Clone's `lib/hdcore/`): code with no Arduino calls, with Unity tests under `test/test_native_*`.
- **Test location** (John, 2026-11-27): tests that need a place on Earth use San José International Airport (SJC, about 37.36° N, 121.93° W). Never John's home coordinates: they stay in the board's flash, out of this public repo.
- **Licensing:** `GPL-2.0-or-later` (`LICENSE`), matching HD_Remote_Clone's firmware so code can move between them. Every new source file starts with `// SPDX-License-Identifier: GPL-2.0-or-later` (`#` for scripts).

## Design rules
- **The page mirrors the shades** (John, 2026-11-25): every control shows the position it sends, so the page never offers a command whose result it can't draw. That's why there are no up/down arrows and no All column. Positions shown are the last ones *sent*; the shades don't report back.
- **Nothing is sent from inside a request.** Web and serial commands add jobs to the queue (`src/txqueue.*`) and return; `loop()` steps the queue. Keep the loop non-blocking, with one exception: while a command is on air, `loop()` waits for it (up to about 1.8 s), because HD_Remote_Clone sends each command's phases back to back (see **RF protocol**).
- **Protocol facts come from HD_Remote_Clone** (`docs/RF_PROTOCOL.md`, `docs/FIRMWARE.md`): cite them, keep frame layouts and timings identical, and don't re-derive them here. A finding that changes a protocol fact belongs in that repo's docs.
- **Credit others** (John, 2026-12-09): every use of someone else's work or findings, in docs, code comments and commit messages, names them and its source: HD_Remote_Clone, Hunter Douglas manuals and guides, borrowed code with its licence. Quotations are marked as quotations, with their source; nothing of theirs reads as ours. For Christopher Spitler's [spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf) (the original Platinum RF research, including the position frames), name him and the project, cite the file and the commit read, and note its docs licence (CC-BY-SA-4.0 OR AGPL-3.0-or-later); summarise in our own words, since copying its text would bring in that licence's terms.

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

**Not RF protocol: queue merging** (John, 2026-11-26: keep it on). Every frame it produces is one HD_Remote_Clone's `pos` sends the same way, e.g. `pos 0A 255`. **The remote ID:** one learned from a remote (`bridge`/`rid`) first, else HD_Remote_Clone's (`hd`/`rid`, read-only) (John, 2026-12-09); never printed or served.

## Shades (stable facts)
- Every shade has **one moving rail** (John, 2026-11-25). **Top-down**: fabric from the top of the window down to the rail. **Bottom-up**: fabric from the bottom up to the rail.
- In John's house groups 1 and 3 are top-down, 2 and 4 bottom-up. Each board keeps its own types and names in flash, set over serial (`src/shadegroups.*`); a new board starts all **mixed** (John, 2026-12-10). A group may hold both types (John, 2026-12-10).
- A position is the **rail's height**, 0 at the bottom to 255 at the top, on both types (evidence: `docs/FIRMWARE.md`, "What it relies on").

## Safety
- **Remote IDs are private:** never commit one (the repo is public). Redact as `xx xx` / `yy yy`, as HD_Remote_Clone does.
- Any transmit path keeps HD_Remote_Clone's **5 s cap** on a single send; never Master Reset an original remote.
- The page's login stays optional (John, 2026-12-09); the page says when none is set. Other websites are blocked (John, 2026-12-09: build it): every request must name the bridge's IP or hostname (`bridge::hostAllowed`), and every `POST` must carry `X-Shade-Bridge: 1`. Learning a remote stays off the page: it's part of setup over USB serial (John, 2026-12-09).

## Where things live
| Topic | File |
|---|---|
| Docs layout (John, 2026-12-10: "Go with the layout, add CHANGELOG and glossary"): README is the index, with status, glossary, next steps | `README.md` ("Where things are") |
| Using the page; serial commands, Web API, how it works; building one | `docs/USING.md`; `docs/FIRMWARE.md`; `docs/BUILD.md` |
| Tests, evidence; versions and their evidence | `TESTING.md`; `CHANGELOG.md` |
| Ideas being explored, one page each | `docs/FEATURE_EXPLORATION.md`, `docs/features/` |
| Send queue, presets in flash | `src/txqueue.*` |
| The merge rule, hostname checking, Host header checking, schedule timing, "one remote heard", group types and names, UTF-8 checking (host-tested) | `lib/bridgecore/src/`, `test/test_native_*/` |
| Learning a remote's ID over serial (Clone ID; not `learn.h`: that's the library's) | `src/remote.*` |
| nRF24 sending and listening, which remote ID is used | `src/radio.*` |
| HTTP routes, login, Host and header checks | `src/web.*` |
| Group types and names | `src/shadegroups.*`; rules in `lib/bridgecore/src/groups.*` |
| The page (HTML/CSS/JS in one string) | `src/page.h` |
| Serial console, setup, loop | `src/main.cpp` |
| Wi-Fi, saved settings, hostname, mDNS | `src/net.*` |
| Preset schedules, time zone, NTP clock (not `sched.h`: that's a system header) | `src/schedules.*` |
| RF protocol, frame timings, shade tests | HD_Remote_Clone `docs/RF_PROTOCOL.md`, `docs/FIRMWARE.md` |
