# Feature exploration

Ideas being explored for the bridge, and what's been built of them. Each idea has its own page under [features/](features/), which says who raised it and when, what it rests on, what was decided, what was built and with what evidence, and what's still unknown. Ideas that prove useful may move into HD_Remote_Clone's [FEATURE_IDEAS.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FEATURE_IDEAS.md).

**Summary (checked 2026-12-10)**

| Idea | Built | Decided (John) | Open |
|---|---|---|---|
| [Combine commands](features/merging.md) | Yes: waiting positions to the same target share one frame, and a newer target replaces a waiting one. Host-tested, checked on the board, confirmed live by John | Keep merging on | A new target while a shade is moving; masks `0F` and `FF` untried for positions |
| [Schedules and a sun trigger](features/schedules.md) | One daily clock time per preset, with NTP and a time zone set from the page. Checked over the API in dry run; page controls confirmed by John | Every preset can be scheduled; clock time first; "around now" later; no follow-up resend; tests use SJC | Not built: "around now", the sun-elevation trigger, learning the threshold. For John: location setup, how the threshold is learned, what happens at sunset |
| [Clone ID](features/clone-id.md) | Learning over serial: rule host-tested; confirmed working on the board by John (0.5.6, 2026-12-09) | Serial only: part of setup over USB; the learned ID comes first; group commands only. (John sees the bridge with no IR emitter) | Which groups it can move; shared identity; which sources to accept. [No working remote](features/clone-id.md#no-working-remote): pairing without IR, as the App Bridge did with the shade's button (frame unknown; a test is proposed for HD_Remote_Clone) |
| [Group names and types](features/group-types.md) | Types (top-down, bottom-up, mixed) and names set over serial, kept in flash (0.5.9). Host-tested; page rendered against a mock API; checked on the board over serial and the API; a mixed group and names on the board's page confirmed by John | Build it; a new board starts mixed; presets and the log don't need the names | A fresh board starting all mixed (deferred) |

The checklist for the first user test, which was on this page, is now in [TESTING.md](../TESTING.md#first-user-test); its results are not yet recorded.
