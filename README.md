# HD Shade Bridge

Set your Hunter Douglas **Platinum Technology** shades from a phone, tablet or computer. A small ESP32 board on your home Wi-Fi serves the page and sends the radio commands: no app to install, no cloud.

<img src="docs/screenshot-dark.png" width="560" alt="Shade bridge page in dark theme: four group columns, each headed by its name (livingroom-mid, bedroom-mid, livingroom-sides, bedroom-sides) with its group number and type beneath (GRP 1 Top-down, GRP 2 Bottom-up, GRP 3 Top-down, GRP 4 Bottom-up), the percentage the fabric covers, and a window graphic whose fabric is dragged to set the position: hanging from the top for groups 1 and 3, rising from the bottom for 2 and 4. Below: preset buttons (Bedtime, Waketime, Sunset), each listing its groups and percentages and its daily time (9:00 PM, 5:30 AM, 2:00 PM), an Edit button, and a Save current positions as a preset panel">

> Personal hobby project. Not affiliated with or endorsed by Hunter Douglas. "Hunter Douglas" and "Platinum" are their trademarks and are used here only to say what this works with.

**In short (summary checked 2026-12-11)**

- **What you can do:** drag a shade to the height you want, save positions you like as presets, and run a preset with one tap or at a set time each day.
- **What you need:** an ESP32 board, an nRF24L01+ radio module, a capacitor and some jumper wires, plus a working Platinum remote already paired to your shades. The bridge learns that remote's ID and sends the same commands.
- **What setting it up takes:** connecting the wires, loading the firmware with [PlatformIO](https://platformio.org/), and typing a few commands over USB. After that it runs from a phone charger.
- **What it can't do:** see where a shade really is. Shades don't report back, so the page shows the last position it sent. There's no home-automation integration.
- **Who can use it:** anyone on your home network, unless you set a login ([details](docs/FIRMWARE.md#what-it-relies-on)).
- **How proven it is:** it works in one household ([Status](#status) gives the evidence). It's an experiment and a companion to [HD_Remote_Clone](https://github.com/digamesystems/HD_Remote_Clone), the open replacement for the Platinum handheld remote, and may be folded into it.

**Trying it on your own shades? [Tell us how it went](CONTRIBUTING.md)**, whether it worked or not. Small fixes are welcome too, and the logic tests run on a PC with no hardware.

## Where things are

| Want to… | Go to |
|---|---|
| **Build one and control your shades** | **[docs/BUILD.md](docs/BUILD.md)** |
| Use the page: presets, schedules, what the drawing means | [docs/USING.md](docs/USING.md) |
| Look up a serial command or the Web API, or see how it works inside | [docs/FIRMWARE.md](docs/FIRMWARE.md) |
| See what changed in each version, and the evidence | [CHANGELOG.md](CHANGELOG.md) |
| Run the tests, or see what counts as evidence | [TESTING.md](TESTING.md) |
| See the ideas being explored, and what's built of them | [docs/FEATURE_EXPLORATION.md](docs/FEATURE_EXPLORATION.md) |
| Look up a word used here | [docs/GLOSSARY.md](docs/GLOSSARY.md) |
| Report how it went, or send a small fix | [CONTRIBUTING.md](CONTRIBUTING.md) |
| Understand the radio frames themselves | HD_Remote_Clone's [RF_PROTOCOL.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/RF_PROTOCOL.md) |

## Quick start

Building one from parts (an ESP32 dev board, an nRF24L01+ module, a capacitor and jumpers) is in [docs/BUILD.md](docs/BUILD.md). In short, with [PlatformIO](https://platformio.org/) (`platformio.ini` expects the board on **COM11**; change `upload_port` and `monitor_port` to match yours):

```
pio run -t upload      # build and flash
pio device monitor     # serial console, 115200 baud
```

Then, in the console:

```
wifi scan
wifi ssid <your network>
wifi pass <your password>
wifi connect
```

The board prints its address when it connects; `http://shade-bridge.local/` usually works too. Then learn your remote's ID (`remote learn`, then `remote save`: see [BUILD.md](docs/BUILD.md#learn-your-remotes-id)) and open the page ([USING.md](docs/USING.md)). The ESP32 only joins **2.4 GHz** Wi-Fi.

## Goals

- **Echo some of the Platinum App Bridge's everyday features** in a page that's easy to use from a phone or tablet: setting each group's position, and one-tap scenes (presets). Up/down arrows were left out on purpose: the page only offers controls whose result it can show.
- **Keep it simple.** One small ESP32 firmware, no app to install, and no cloud: the page is served by the device itself.
- **Find out what's worth keeping.** This is largely an experiment. Anything that proves useful is meant to move into HD_Remote_Clone, where the [Web interface and an always-on bridge](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FEATURE_IDEAS.md#web-interface-and-an-always-on-bridge) section of its feature ideas describes the larger plan.

## Status

The latest evidence for each part; earlier evidence is in [CHANGELOG.md](CHANGELOG.md). "John" here and in the other docs is John Price, the author.

| Part | State |
|---|---|
| Wi-Fi setup over the serial console, kept in flash | ✅ working: reconnects after every flash and reboot, and after a move to a phone charger (John, 2026-11-26) |
| Web page and JSON API | ✅ working: used from a phone and a desktop browser (2026-11-26). 0.5.12 on the breadboard: `404` for an unknown preset, board test 21/21 (2026-12-10); bad bytes in text host-tested, not tried on the board |
| Send queue with HD_Remote_Clone's timings, merging waiting positions | ✅ working: host-tested (11 tests); merging live from a preset saved on the page (John, 2026-11-27) |
| Sending over an nRF24, exactly as HD_Remote_Clone does | ✅ working on HD_Remote_Clone's handheld (John, 2026-11-26) and on a dev board with the nRF24 on jumpers (John, 2026-12-10) |
| Presets: run, save, update, delete; kept in flash | ✅ working: checked over the API on the board (2026-11-25); used from the page by John (2026-11-26); Update confirmed by John (0.5.11, 2026-12-10) |
| Schedules: a daily time for any preset; NTP clock, time zone set from the page | ✅ working: checked over the API in dry run (2026-11-27); page controls confirmed by John (2026-11-27). 0.5.12's schedule fixes: flashed, not yet tried |
| Network name, set over serial (`name`) | ✅ working: checked on the handheld; confirmed by John (2026-11-27) |
| Blocking other websites (Host check, required header) | ✅ working: host-tested; board test 23/23 (0.5.8, 2026-12-09); page confirmed by John (2026-12-09) |
| Group types (top-down, bottom-up, mixed) and names, set over serial | ✅ working: host-tested; on the board's page, confirmed by John (0.5.9, 2026-12-10). A fresh board starting all mixed not yet tried |
| Learning a remote's ID by listening (`remote learn`, serial only) | ✅ working: host-tested; confirmed on the handheld by John (0.5.6, 2026-12-09). 0.5.7's change (the ID no longer printed): flashed, not yet seen |
| Position is the rail's height, on every shade | ✅ every shade in the house tested; the page matches how they look (John, 2026-12-10). Details: [FIRMWARE.md](docs/FIRMWARE.md#what-it-relies-on) |

## Open questions and next steps

1. Schedules: "around now" (John, 2026-11-27) and the sun trigger. Design in [features/schedules.md](docs/features/schedules.md).
2. Run the [first user test](TESTING.md#first-user-test) and turn whatever trips the tester up into page changes.
3. Measure the miss rate over many more commands ([Wi-Fi and the shade radio](docs/FIRMWARE.md#what-it-relies-on)).
4. A user with no working remote: pairing without IR, as the App Bridge did with the shade's own button. Learning an ID from a paired remote works (John, 2026-12-09) and stays part of setup over USB serial (John, 2026-12-09). Options in [features/clone-id.md](docs/features/clone-id.md#no-working-remote).
5. Decide what moves into HD_Remote_Clone, and how.

## License and credits

Copyright © 2026 John Price.

Licensed under the GNU General Public License, version 2 or (at your option) any later version (`GPL-2.0-or-later`), the same as HD_Remote_Clone's firmware, so code can move between the two projects. See [LICENSE](LICENSE). Source files carry an `SPDX-License-Identifier` line.

Protocol facts (frame formats and timings) come from HD_Remote_Clone's documentation. The original RF research is Christopher Spitler's [spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf) (docs licensed CC-BY-SA-4.0 OR AGPL-3.0-or-later): it identified the Platinum frames, including the absolute-position frames (`50`/`32`) this bridge sends, and its findings on how the original App Bridge pairs shades are summarised, in our own words, in [docs/features/clone-id.md](docs/features/clone-id.md#no-working-remote).
