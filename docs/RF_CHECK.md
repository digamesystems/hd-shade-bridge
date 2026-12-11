# The RF check

The bridge sends exactly what HD_Remote_Clone's firmware sends, the same way (rule: John, 2026-11-26). A change to what goes on air starts in HD_Remote_Clone and is then copied here. This check, run before every flash of the board ("d"), keeps the two in step.

## How to run it

Compare against HD_Remote_Clone's current `main`, read through `gh` or a fresh clone, never from memory, item by item:

| What | Bridge | HD_Remote_Clone |
|---|---|---|
| Air settings: 2 Mbps, address `E7E7E7` (width 3), CRC-16, auto-ack off, no retries, static 5-byte payload, PA level | `src/radio.cpp` | `src/rf_tools.cpp` `prepareWake()`, `txPa` |
| Re-applying those settings before each command | `src/radio.cpp` | `sendGroup()` / `sendPosition()` call `prepareWake()` |
| Channels 33/52/71, rotation restarting at 33 for each phase, packets back to back for the whole phase, and a command's phases back to back | `src/radio.cpp` `sendPhase()`, `src/txqueue.cpp` `poll()` | `rotateBurst()`, `sendGroup()`, `sendPosition()` |
| Frame layouts: `ID ID 20 GG A1/A2` then `21/22`; `ID ID 50 MM PP` then `32 MM PP` | `src/txqueue.cpp` | `lib/hdcore/src/hd_rf.cpp` `groupPayload()`, `positionPayload()` |
| Timings: group 300 + 330 ms; position 1490 + 300 ms; phase order | `src/txqueue.cpp` `GRP_*`, `POS*` | `src/main.cpp` `kGroupHoldMs`, `kGroupTailMs`; `hd_rf.h` `kPosPhase1Ms`, `kPosPhase2Ms` |
| The 5 s cap on a single send: no phase longer than 5000 ms | `src/txqueue.cpp` `static_assert`s | `src/main.cpp` `kGroupMaxHoldMs`, `kMaxWakeMs` |
| Pins CE 17 / CSN 5 (VSPI), RF24 library version | `src/radio.cpp`, `platformio.ini` | `include/pins.h`, `platformio.ini` |
| Receive settings for learning a remote (same air settings, ch 33, reading pipe 0 on `E7E7E7`, in the same order) | `src/radio.cpp` `startListening()` | `src/rf_tools.cpp` `applyCommon()`, `applyRx()`, `Config` defaults |

If anything differs, stop: report it and don't flash. Otherwise report the HD_Remote_Clone commit checked against, and update the "Checked against" line at the top of `src/radio.cpp`.

## What it doesn't cover

- **Queue merging** isn't RF protocol (John, 2026-11-26: keep it on). It chooses which commands to send, not how: every frame it produces is one HD_Remote_Clone's `pos` sends the same way, e.g. `pos 0A 255`.
- **Which remote ID is used:** one learned from a remote (`bridge`/`rid`) first, else HD_Remote_Clone's (`hd`/`rid`, read-only) (John, 2026-12-09). Never printed or served.
