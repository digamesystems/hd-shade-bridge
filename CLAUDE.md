# HD Shade Bridge

An ESP32 that serves a phone-friendly web page for Hunter Douglas **Platinum** shades on the home network: drag a shade's rail to set its position, run and save presets. A companion to [HD_Remote_Clone](https://github.com/digamesystems/HD_Remote_Clone) (local checkout not assumed; read it through `gh`), and may move into it. It sends through an nRF24 when one is fitted and a remote ID is present; otherwise (or after `radio off`) it's a **dry run** that prints the frames instead.

This file holds rules and stable facts only. Status, plans and results live in the docs (see **Where things live**): **read the relevant doc before working in an area**, and record new findings there, not here.

## Working conventions
- **Shorthand commands** (as in HD_Remote_Clone; letters combine, e.g. "cp", "dcp", run in the order d → c → p):
  - **"d"**: deploy. **First run the RF check, [docs/RF_CHECK.md](docs/RF_CHECK.md)**: if anything differs from HD_Remote_Clone, stop, report it, and don't upload. Then close any serial monitor (below), `pio run -t upload` (builds first; a failed build uploads nothing), then reopen the monitor in its own window: `Start-Process pio -ArgumentList 'device','monitor' -WorkingDirectory <repo>`. Then check the board over HTTP ([TESTING.md](TESTING.md#checks-on-the-board)); clean up test data and say what was left changed.
  - **"c"**: commit all current changes with a descriptive message. Run `pio run` first and halt if it fails: never commit a broken build. The **doc scan** (below) must have been done for every commit, docs-only ones included (John, 2026-11-27): do it now if not. If they touch `lib/` or `test/`, run "t1" too and halt if it fails (John, 2026-11-27).
  - **"t1"**: host tests, `pio test -e native` (outside the sandbox). Needs MSYS2's g++ on the PC.
  - **"t2"** (John, 2026-12-09): board tests, `python scripts/t2_web.py <board address>` (outside the sandbox; `BRIDGE_WEB_PASS` if a login is set), never in CI. They must change nothing on the board and move no shade.
  - **"p"**: push to `origin/main` (**public** repo digamesystems/hd-shade-bridge). Before pushing, run the attribution check (see **Credit others**) on everything the push adds or changes (John, 2026-12-09); halt and fix if one is missing, and say what was checked. The pre-push hook (**Safety**) then checks for remote IDs. GitHub Actions runs the host tests and builds the firmware on every push: check the run afterwards.
- **Serial port:** `upload_port` / `monitor_port` in `platformio.ini` (COM11). If COM11 is missing, look for the "Silicon Labs CP210x" entry (`Get-CimInstance Win32_PnPEntity`) and ask before changing `platformio.ini`. Run every `pio` command (builds too) and any serial access **outside the Bash sandbox**: inside it the port reads as missing.
- **Build errors** `ranlib`/`ar: unable to rename … File exists`: the repo is in Dropbox, and Windows Defender scanning new files was the likely cause. Check that `.pio/` still has Dropbox's ignore marker and Defender's exclusion, and retry.
- **Closing the serial monitor** (John, 2026-11-26): close a running `pio device monitor` whenever the serial port is needed, without asking, and reopen it afterwards. Use exactly `powershell -NoProfile -ExecutionPolicy Bypass -File scripts/close-monitor.ps1` from the repo root (PowerShell tool); that command is allowed in `.claude/settings.json`, and the script stops nothing but `pio device monitor` processes.
- **Images in the repo** (John, 2026-12-09): use the images John gives as they are; he manages any edits to them.
- **Firmware version** (John, 2026-11-26): `FW_VERSION` in `src/version.h`, `X.Y.Z`; bump the last number with each new feature or user-visible fix, and add a `CHANGELOG.md` entry. A change with no visible effect (a refactor, tests) doesn't bump it.
- **Doc scan after every change** (John, 2026-11-26): before calling a change done or committing it, read the docs against the code as it now is and fix whatever is stale, in the same change: every doc in the README's "Where things are" table, summaries first (`TESTING.md`'s test counts; a `CHANGELOG.md` entry for a new version; `docs/features/*.md`'s "Built" notes and open items); this file and `docs/RF_CHECK.md`; code comments and help text that describe behaviour (`help` in `src/main.cpp`, file headers). Every ✅ / "working" / "fixed" names its evidence. **Length** (John, 2026-11-27): remind John when a `.md` passes about 2,000 words (`wc -w`) and has no summary at its top; don't add one without his go-ahead. A summary still right gets today's date in its "summary checked" line. In the summary, say what was checked and what was changed, or that nothing was stale.
- **Nothing is called working without evidence** (John, 2026-11-27): in docs, status tables, commit messages, memory or replies, a feature, a fix or anything physical is never called implemented, fixed or working until a test or a person's confirmation shows it; a build, a flash or code that looks right is not evidence. Each claim names its evidence and date; until then, "built, not yet tested" or "flashed, not yet tried". Details: [TESTING.md](TESTING.md#what-counts-as-evidence).
- **Decisions come only from John.** Record a project decision (docs, this file, commit messages, code comments, memory) only when John states it directly ("decided", "go with X", or an equally clear instruction). Discussion, a question, or agreeing something is reasonable is not a decision; if something looks decided, quote the wording to record and ask. Attribute ideas and decisions with name and date, e.g. "Idea (John, 2026-11-25)"; label Claude's input "Proposed (Claude)" or "Recommended (Claude)". Facts John reports are observations, recorded as reported.
- **Host-testable logic in `lib/bridgecore/`** (as HD_Remote_Clone's `lib/hdcore/`): code with no Arduino calls, with Unity tests under `test/test_native_*`.
- **Test location** (John, 2026-11-27): SJC (see [TESTING.md](TESTING.md#what-counts-as-evidence)). Never John's home coordinates: they stay in the board's flash, out of this public repo.
- **Licensing:** `GPL-2.0-or-later` (`LICENSE`), matching HD_Remote_Clone's firmware so code can move between them. Every new source file starts with `// SPDX-License-Identifier: GPL-2.0-or-later` (`#` for scripts).

## Design rules
- **The page mirrors the shades** (John, 2026-11-25): every control shows the position it sends, so the page never offers a command whose result it can't draw. That's why there are no up/down arrows and no All column. Positions shown are the last ones *sent*; the shades don't report back.
- **Nothing is sent from inside a request.** Web and serial commands add jobs to the queue (`src/txqueue.*`) and return; `loop()` steps the queue. Keep the loop non-blocking, with one exception: while a command is on air, `loop()` waits for it (up to about 1.8 s), because HD_Remote_Clone sends each command's phases back to back.
- **RF protocol: same as HD_Remote_Clone** (John, 2026-11-26): don't change code that affects what goes on air, or how, in any way that differs from HD_Remote_Clone; a change starts there and is copied here. Protocol facts come from its `docs/RF_PROTOCOL.md` and `docs/FIRMWARE.md`: cite them, keep frame layouts and timings identical, and don't re-derive them; a finding that changes one belongs in that repo. What the check covers, and what it doesn't (queue merging, which remote ID): [docs/RF_CHECK.md](docs/RF_CHECK.md).
- **Credit others** (John, 2026-12-09): every use of someone else's work or findings, in docs, code comments and commit messages, names them and its source (HD_Remote_Clone, Hunter Douglas manuals and guides, borrowed code with its licence). Quotations are marked as quotations, with their source; nothing of theirs reads as ours. Christopher Spitler's [spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf): name him and the project, cite the file and commit read, note its docs licence (CC-BY-SA-4.0 OR AGPL-3.0-or-later), and summarise in our own words; the README's and BUILD.md's credits show the form.

## Shades (stable facts)
- Every shade has **one moving rail** (John, 2026-11-25); a position is the rail's height, 0 at the bottom to 255 at the top, on both types. Terms: `docs/GLOSSARY.md`; evidence: `docs/FIRMWARE.md`, "What it relies on".
- In John's house groups 1 and 3 are top-down, 2 and 4 bottom-up. Each board keeps its own types and names in flash, set over serial; a new board starts all **mixed**, and a group may hold both types (John, 2026-12-10).

## Safety
- **Remote IDs are private:** never commit, print or serve one (the repo is public). Redact as `xx xx` / `yy yy`, as HD_Remote_Clone does. The pre-push hook `scripts/hooks/pre-push` (copied from HD_Remote_Clone) refuses a push containing an ID listed in the untracked `.git/private-ids`; enabled per clone with `git config core.hooksPath scripts/hooks`. John keeps that file; never read it aloud or copy it.
- Any transmit path keeps HD_Remote_Clone's **5 s cap** on a single send; never Master Reset an original remote.
- The page's login stays optional (John, 2026-12-09); the page says when none is set. Other websites are blocked (John, 2026-12-09: build it): every request must name the bridge's IP or hostname, and every `POST` must carry `X-Shade-Bridge: 1`. Learning a remote stays off the page: it's part of setup over USB serial (John, 2026-12-09).

## Where things live
Docs layout (John, 2026-12-10: "Go with the layout, add CHANGELOG and glossary"). The code's layout is in `docs/FIRMWARE.md`, "How it works".

| Topic | Read |
|---|---|
| What it is, status, next steps, and an index of the docs | `README.md` |
| Terms | `docs/GLOSSARY.md` |
| What others can send: reports and small fixes (John, 2026-12-11); the issue template | `CONTRIBUTING.md`, `.github/ISSUE_TEMPLATE/report.md` |
| The page and how people use it | `docs/USING.md` |
| Serial commands, Web API, how it works, code layout, what it relies on | `docs/FIRMWARE.md` |
| Building a bridge from parts, for others | `docs/BUILD.md` |
| Tests, the board checks, evidence, the first user test | `TESTING.md` |
| Versions and their evidence | `CHANGELOG.md` |
| Ideas being explored, one page each | `docs/FEATURE_EXPLORATION.md`, `docs/features/` |
| The RF check before "d" | `docs/RF_CHECK.md` |
| RF protocol, frame timings, shade tests | HD_Remote_Clone `docs/RF_PROTOCOL.md`, `docs/FIRMWARE.md` |

Name traps: learning a remote is `src/remote.*` (`learn.h` is `lib/bridgecore`'s rule for it); schedules are `src/schedules.*` (`sched.h` is a system header).
