# Testing

How the bridge is tested, and what counts as evidence that something works. Tests come in tiers by what they need, as in HD_Remote_Clone's [TESTING.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/TESTING.md).

| Tier | Needs | Run |
|---|---|---|
| 1. Host tests | A PC with a C++ compiler; no board | `pio test -e native`, and on GitHub with every push |
| 2. Board test | A flashed bridge on the same network | `python scripts/t2_web.py <board address>` |
| Checks on the board | A flashed bridge; for sending, shades | By hand, over the JSON API and serial |
| User tests | A person and the page | [First user test](#first-user-test) |

## Tier 1: host tests

```
pio test -e native
```

Unity tests that run on the PC in seconds, for the logic in [lib/bridgecore/](lib/bridgecore/src), which has no Arduino code and is shared by the firmware and the tests. On Windows it needs a host compiler such as MSYS2's g++. GitHub Actions runs the same command on every push ([checks.yml](.github/workflows/checks.yml)).

| Suite | Covers | Tests |
|---|---|---|
| `test_native_merge` | Merging waiting positions: same target, newer target, overlaps, the job being sent, the up/down barrier, a full queue | 11 |
| `test_native_hostname` | The network name set with `name`: allowed characters, hyphens, length, lowercasing | 6 |
| `test_native_schedule` | Clock parsing and formatting, the time-zone table, when a schedule fires (its minute, once a day, not just after a boot, clocks going back or forward, midnight) | 10 |
| `test_native_learn` | "One remote heard" when learning a remote's ID: too few frames, two remotes, a stray frame, red-mode presses | 12 |
| `test_native_hostcheck` | Which `Host` headers the web server accepts, DNS-rebinding names refused | 6 |
| `test_native_groups` | Group types and names: aliases, unknown types, name length and characters, markup kept as text | 9 |
| `test_native_utf8` | Which bytes count as valid UTF-8 in the JSON the bridge sends | 6 |

**Rule:** logic that can run without hardware goes in `lib/bridgecore/` with a host test, not in `src/`.

## Tier 2: board test

```
python scripts/t2_web.py <board address>      e.g. 192.168.1.20 or shade-bridge.local
```

Checks the web server of a flashed bridge over the network: requests must name the bridge's own IP or hostname, every `POST` must carry `X-Shade-Bridge: 1`, the bridge never grants cross-site (CORS) permission, the page sends the header, and `/api/status` says whether a login is set. If a login is set (`web pass`), put the password in `BRIDGE_WEB_PASS`, or the login checks are skipped.

It changes nothing on the board and moves no shade: every `POST` it sends is one the bridge refuses even past the checks. It needs a board, so it's run by hand, never in CI. Python 3's standard library only.

## Checks on the board

After flashing, a change is exercised over the JSON API ([FIRMWARE.md](docs/FIRMWARE.md#web-api)) with `curl` or the page, at the address `wifi status` prints. `POST`s need `-H 'X-Shade-Bridge: 1'`. To check the queue without moving any shade, turn the radio off first (`radio off` on serial): a dry run prints each frame instead of sending it. Test data is cleaned up afterwards.

Anything physical (a shade moving, the page looking right on a phone) is confirmed by a person.

## Checks that run without being asked

- **GitHub Actions** runs the host tests and builds the board firmware on every push ([checks.yml](.github/workflows/checks.yml)), so a broken build can't reach `main` unnoticed. Nothing is flashed.
- **A pre-push hook** ([scripts/hooks/pre-push](scripts/hooks/pre-push), copied from HD_Remote_Clone's) refuses a push if any file or commit in it contains a private remote ID. The IDs are never in the repo: the hook reads them from `.git/private-ids`, one per line as two hex bytes (`ab cd`), and matches the spellings an ID can take (`abcd`, `ab cd`, `0xab, 0xcd`, decimal). Enable it once per clone with `git config core.hooksPath scripts/hooks`. Without the file it warns and lets the push through.
- **Before each flash**, the [RF check](docs/RF_CHECK.md) compares what the bridge sends with HD_Remote_Clone's firmware.

## What counts as evidence

Nothing is called working without evidence: a test that passed, or a person's confirmation. A build that compiles, a flash that succeeds, or code that looks right is not evidence. Every ✅ in the README and every "working" in the docs names its evidence and date, e.g. "host-tested; confirmed by John on the shades (2026-11-27)". Until then, a change is "built, not yet tested" or "flashed, not yet tried". [CHANGELOG.md](CHANGELOG.md) keeps the evidence for each version.

**Test location:** tests that need a place on Earth use San José International Airport (SJC, about 37.36° N, 121.93° W), never a real home's coordinates.

## First user test

**Raised by John (2026-11-26):** hand the page to a first-time user, a household member, with the radio live (fw 0.5.1), and see where they get stuck. The page has so far been tried only by the person who designed it.

**What to watch (Proposed, Claude; updated for the page as of 0.5.12, 2026-12-11):**

- **No explanation first.** Does the tester find, unaided, that you drag the rail (or tap where you want it)? Do they read "61%" as the share of the window the fabric covers, and do the group names tell them which shades are which? This tests the design rule that the page mirrors the shades.
- **The pause while a command is on air.** The page waits about 2 s a command (each command goes out as HD_Remote_Clone sends it, phases back to back). Does it look stuck, and do they tap again? Repeats are harmless (a newer target replaces a waiting one), but a "sending…" cue may be needed.
- **Running and saving a preset.** Ask them to run one, then set a couple of shades and save them as a new preset. Watch the group checkboxes and the name field.
- **Edit.** Ask them to give a preset a daily time, to change an existing preset's positions (**Update**), and to delete one. Are the edit cards clear, does "paused" make sense, and is **Done** easy to find?
- **Where they get stuck**, in their own words.

**Results:** not yet recorded. Add what the tester ran into here, and the changes that follow from it.
