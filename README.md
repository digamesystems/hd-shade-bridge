# HD Shade Bridge

An experiment: a simple phone-and-tablet web UI for Hunter Douglas **Platinum Technology** shades, served by an ESP32 on the home network. It's a companion to [HD_Remote_Clone](https://github.com/digamesystems/HD_Remote_Clone), the open replacement for the Platinum handheld remote, and may eventually be folded into that project.

> Personal hobby project. Not affiliated with or endorsed by Hunter Douglas. "Hunter Douglas" and "Platinum" are their trademarks and are used here only to say what this works with.

**TL;DR (summary checked 2026-12-10)**

- **What it is:** ESP32 firmware that serves a page on the home Wi-Fi. On it you drag a shade group's rail to set its position, run, save and delete presets, and give any preset a daily time. No app and no cloud.
- **What goes on air:** exactly what HD_Remote_Clone's firmware sends, sent the same way (frames, timings, channels), through an nRF24, with a remote ID learned from a paired remote (`remote learn`) or, failing that, the one HD_Remote_Clone stored on the same board. Without a radio or an ID it's a dry run: the frames are printed on serial instead.
- **The page mirrors the shades:** it offers only controls whose result it can draw, so there are no up/down arrows. The positions it shows are the last ones sent; the shades don't report back.
- **One queue:** the page, the serial console and the schedules all add to one send queue. A position command takes about 1.8 s on air. Waiting positions are merged, so groups headed for the same position share one frame.
- **Setup:** Wi-Fi is set over serial once. Each group's shade type and name are also set over serial, as a separate task; after that the board needs only USB power. The page has no login unless `web pass` sets one, and it's plain HTTP. From 0.5.8 the bridge answers only requests addressed to its own IP or name, and commands need a header other websites can't add (board-tested, 2026-12-09).
- **Where it runs and what's shown working:** see the Status table below; each row names its evidence.

## Goals

- **Echo some of the Platinum App Bridge's everyday features** in a page that's easy to use from a phone or tablet: setting each group's position, and one-tap scenes (presets). Up/down arrows were left out on purpose: the page only offers controls whose result it can show.
- **Keep it simple.** One small ESP32 firmware, no app to install, and no cloud: the page is served by the device itself.
- **Find out what's worth keeping.** This is largely an experiment. Anything that proves useful is meant to move into HD_Remote_Clone, where the [Web interface and an always-on bridge](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FEATURE_IDEAS.md#web-interface-and-an-always-on-bridge) section of its feature ideas describes the larger plan.

## Status

| Part | State |
|---|---|
| Wi-Fi setup over the serial console, credentials kept in the ESP32's flash | ✅ working: set up by John on the dev module and the handheld; reconnected after every flash and reboot checked over the API since 2026-11-25, and after a move to a phone charger (John, 2026-11-26) |
| Web page and JSON API | ✅ working: used from a phone and a desktop browser; runs on its own from a phone charger after setup (2026-11-26). From 0.5.12 text that isn't valid UTF-8 (a Wi-Fi network's name can be any bytes) goes out as U+FFFD, so it can't make the JSON unreadable: the check host-tested (6 tests), built, not yet tried on the board; running an unknown preset now answers `404`, as documented (it was `400`): built, not yet tried |
| Send queue with HD_Remote_Clone's frame timings, merging waiting positions | ✅ working: host-tested (11 tests); merging checked on the board in dry run (2026-11-27) and live from a preset saved on the page (0.5.2, John, 2026-11-27). Marked working on 2026-11-26 before any of that; corrected |
| Sending over an nRF24, exactly as HD_Remote_Clone does | ✅ working on HD_Remote_Clone's handheld: Bedtime and a preset saved from the page (Afternoon Sun), alternated 5 times each, with no misses (John, 2026-11-26). On HD_Remote_Clone's old breadboard with its IR parts removed (an ESP32 dev board on a screw-terminal breakout, the nRF24 on jumpers, no 10 µF capacitor): works fine, as reported by John (0.5.8, 2026-12-10) |
| Presets: run, save from the page's positions, delete; kept in flash | ✅ working: save, replace, delete, error cases and survival across a reboot checked over the API on the board (2026-11-25); saved and run from the page by John (2026-11-26) |
| Network name, set over serial (`name`), kept in flash | ✅ working: on the handheld, set to `shade-test`, rebooted, found as `shade-test.local` while `shade-bridge.local` was gone, then set back (2026-11-27). Confirmed working by John (2026-11-27) |
| Schedules: a daily clock time for any preset, kept in flash; time from NTP in a time zone set from the page | ✅ working on the handheld, checked over the API in dry run (2026-11-27): time zone set, the bridge's clock matched the PC's, a preset fired in its minute through the queue, schedules and zone survived a reboot, and nothing fired after a reboot inside a schedule's minute. The page's controls confirmed by John on PC and phone (2026-11-27). From 0.5.12, built, not yet tried: a schedule due while learning a remote is skipped instead of sent when listening ends, and a schedule's preset name is trimmed as the preset's is, so deleting `"Bedtime "` over the API no longer leaves Bedtime's schedule behind |
| Blocking other websites: requests must name the bridge's own IP or hostname, and every `POST` must carry `X-Shade-Bridge: 1` | ✅ working on the handheld (0.5.8, 2026-12-09): the Host rule host-tested (6 tests); the board test (`scripts/t2_web.py`) passed all 23 checks, login ones included with a temporary password, after finding all 11 gaps it looks for on 0.5.7. The page used after the change, footer showing "no login set": confirmed by John (2026-12-09) |
| Group types (top-down, bottom-up, mixed) and names, set over serial and kept in flash; a mixed group drawn as its rail only (0.5.9) | ✅ working on the breadboard's page: a mixed group showed its rail with no fabric and looks right, and names show up (John, 2026-12-10). A fresh board starting all mixed not yet tried (deferred by John, 2026-12-10). The type and name rules host-tested (9 tests); the page rendered in headless Edge against a mock API with one group of each type and a name holding `<b>`, `&` and quotes, shown as text; on the board (2026-12-10) the update kept the board's old types, a name and types set over serial showed in `/api/groups` and survived a reboot, bad group numbers, types and over-long names were refused, and the board test passed (21 checks) |
| Remote ID | Borrowed from HD_Remote_Clone's flash on the same board, unless one has been learned |
| Learning a remote's ID by listening (`remote learn`, serial only), kept in the bridge's own flash and used ahead of the borrowed one | ✅ working: the "one remote heard" rule host-tested (12 tests); learning confirmed working on the handheld by John (0.5.6, 2026-12-09). 0.5.7 stops printing the ID heard: flashed (2026-12-09), result not yet seen (it needs a learn) |

The bridge transmits when it finds an nRF24 and a remote ID: one learned from a remote, or else the one HD_Remote_Clone's firmware stored on the board. Otherwise, or after `radio off` on serial, it runs as a **dry run**: every command goes through the real queue, with the real frames and timings, but each frame is printed on the serial console instead of transmitted, and no shade moves. The page shows a banner in dry run, and its footer shows the firmware version and radio state.

## The page

<img src="docs/screenshot-dark.png" width="560" alt="Shade bridge page in dark theme: four group columns, each headed by its name (livingroom-mid, bedroom-mid, livingroom-sides, bedroom-sides) with its group number and type beneath (GRP 1 Top-down, GRP 2 Bottom-up, GRP 3 Top-down, GRP 4 Bottom-up), the percentage the fabric covers, and a window graphic whose fabric is dragged to set the position: hanging from the top for groups 1 and 3, rising from the bottom for 2 and 4. Below: preset buttons (Bedtime, Waketime, Sunset), each listing its groups and percentages and its daily time (9:00 PM, 5:30 AM, 2:00 PM), an Edit button, and a Save current positions as a preset panel">

The page follows the device's light or dark setting.

- **One column per group (GRP 1–4).** Each shows the shade as a window with its fabric, and the share of the window the fabric covers ("67%"). Drag the fabric's rail, or tap where you want it, and let go to send that position. Positions snap to whole percentages, so two shades that read the same % get exactly the same position, and a preset saved from them sends them in one frame. There are no up/down arrows: a group command runs a shade all the way to a limit without the page knowing, while a drag always shows where the rail was sent.
- **Shade types and names.** Each group is drawn as top-down (fabric hanging from the top), bottom-up (fabric rising from the bottom) or mixed. A group can hold both kinds of shade, since nothing in the protocol stops it (John, 2026-12-10); a mixed group shows only its rail, and its figure is the rail's height ("rail 40%"), which is true for every shade in it. A group can also have a name, e.g. "Bedroom south", shown above "GRP 2". Both are set over serial (`group <n> type …`, `group <n> name …`) and kept in flash. A new board starts with every group mixed; a board that ran 0.5.8 or earlier keeps the types those versions had built in (this house's: groups 1 and 3 top-down, 2 and 4 bottom-up).
- **Presets:** tap one to run it. To make one, set the shades with the drag controls, open **Save current positions as a preset**, give it a name and tick the groups it should set; unticked groups are left alone when it runs. Groups saved at the same position share one frame on air. **Edit** turns each preset into a card with its schedule (below), an **Update** button and a **Delete** button (both ask to confirm); **Done** goes back. **Update** stores the positions last sent to the preset's groups, keeping its name, schedule and place in the list (from 0.5.11; John, 2026-12-10; confirmed working on the breadboard by John, 2026-12-10): set its shades with the drag controls, then tap it. It's refused while a group's position is unknown. To change which groups a preset sets, save it again from the panel under the same name. Up to 12 presets, names up to 24 characters, kept in the ESP32's flash. The first boot adds three examples, HD_Remote_Clone's Bedtime, Waketime and Sunset, with paused times (10:00 PM, 6:00 AM, 6:00 PM) that show what they're for without moving anything (from 0.5.10); they can be deleted or changed like any other.
- **Schedules:** in **Edit**, each preset has a time and a **Daily** box: give it a time and it runs every day at that time (untick Daily to pause it); clear the time to remove it. A scheduled preset shows "⏰ 10:30 PM daily"; a paused one shows its time faintly, "⏰ 6:00 AM, paused". The first time, a banner asks for the time zone: one tap takes the phone's. The footer shows the bridge's own clock, the easiest check that it's right. A schedule that's missed (the bridge was off or rebooting, or, from 0.5.12, listening for a remote with `remote learn`) is skipped, not sent late; if the clocks go back, a time that happens twice runs once; if they go forward, a time that doesn't exist that night doesn't run. The bridge needs internet access for the time (NTP).
- **Activity:** the queue (waiting commands listed in order), a progress bar, a log, and a button to clear the queue. With the radio live, the board can't answer the page while a command is on air (see [How it works](#how-it-works)), so the page doesn't show a command as sending: it pauses, then the log shows the command done. "Sending" and the moving progress bar only appear in dry run.

Positions shown are the last ones *sent*. The shades only receive, so there's no way to read where they actually are.

## Hardware

To build one from parts (an ESP32 dev board, an nRF24L01+ module, a capacitor and jumpers), see [docs/BUILD.md](docs/BUILD.md).

Any ESP32 dev board with Wi-Fi works for the dry run. This one is developed on an ESP32-DevKitC-style board (ESP32-D0WDQ6, 4 MB flash, CP2102 USB-serial) using PlatformIO's `esp32dev` profile.

To send for real, it needs an nRF24L01+ on VSPI with CE on GPIO 17 and CSN on GPIO 5, as on HD_Remote_Clone's breadboard and handheld PCB (see that project's [WIRING.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/WIRING.md) and [pin map](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FIRMWARE.md#pin-map)), and a remote ID paired with the shades. The bridge can learn one by listening to a paired remote (`remote learn` on serial: press a group button and an arrow near the bridge, then `remote save`); it keeps that ID in its own flash and never prints or serves it. Without one, it borrows the ID that HD_Remote_Clone's firmware keeps in the board's flash (read only), so the other easy way to try it is to flash it onto one of HD_Remote_Clone's boards: `pio run -t upload --upload-port COMx`. HD_Remote_Clone's own firmware goes back on with its `pio run -e handheld -t upload`, and its saved settings are untouched. GPIO 4, the IR LED driver on those boards, is held low.

## Quick start

Needs [PlatformIO](https://platformio.org/). `platformio.ini` expects the board on **COM11**; change `upload_port` and `monitor_port` to match yours.

```
pio run -t upload      # build and flash
pio device monitor     # serial console, 115200 baud
pio test -e native     # host tests (needs a C++ compiler on the PC, e.g. MSYS2's g++)
python scripts/t2_web.py <board address>   # board test of the web server's checks, over the network
```

Then, in the console:

```
wifi scan
wifi ssid <your network>
wifi pass <your password>
wifi connect
```

The board prints its address when it connects. It also registers a name, `shade-bridge` unless you change it with `name <hostname>` and `reboot`, with your router and over mDNS, so `http://shade-bridge/` (or `http://shade-bridge.lan/`, depending on the router) and `http://shade-bridge.local/` usually work too; some Android phones don't resolve `.local` names. A DHCP reservation on the router keeps the address fixed. It reconnects on its own after a reboot or power cut.

After setup the board needs only USB power: a phone charger will do. The serial console is only for setup (`wifi …`, `web pass`, `name`, `group …`), `radio on|off`, and watching frames go out. Keep it off batteries: Wi-Fi is always on, which would drain a battery in about a day.

The ESP32 only joins **2.4 GHz** Wi-Fi.

## Serial commands

| Command | What it does |
|---|---|
| `wifi scan` | List nearby networks |
| `wifi ssid <name>` / `wifi pass [password]` | Set the network (blank password for an open network) |
| `wifi connect` | Save the settings and connect |
| `wifi status` | Connection details and the page's address |
| `wifi forget` | Erase the saved network |
| `web pass [password]` | Require a login for the page (user `admin`); blank removes it |
| `grp <1-4\|all> <up\|down>` | Group command |
| `pos <mask> <0-255>` | Position. `mask` is hex group bits, e.g. `05` = groups 1 and 3 |
| `presets` | List the presets, with their schedules |
| `schedule <HH:MM\|on\|off\|clear> <preset>` | Set a preset's daily time, switch it on or off (off = paused), or remove it |
| `tz [zone]` | Show or set the time zone (e.g. `America/Los_Angeles`; US and Canadian zones and UTC), and show the bridge's clock |
| `preset <name>` | Run a preset. A preset's name on its own also works, e.g. `bedtime` |
| `queue` / `clear` | Show the queue / drop jobs that haven't started |
| `groups` | Each group's type and name |
| `group <1-4> type <top-down\|bottom-up\|mixed>` | How the page draws the group (`td` / `bu` also work); nothing sent changes. `mixed`: both kinds in one group |
| `group <1-4> name [text]` | The group's name on the page, up to 24 characters; blank clears it |
| `name [hostname]` | Show the network name, or set it (letters, digits and `-`, up to 32 characters; `name default` = `shade-bridge`). Takes effect after `reboot` |
| `radio [on\|off]` | Show the radio state, or turn transmitting off (dry run) and on again; on at boot |
| `remote` | Where the remote ID comes from: learned (and when), borrowed from HD_Remote_Clone, or none. The ID itself is never shown |
| `remote learn` | Listen on ch 33 for up to 30 s for one remote's group command (press a group button, then an arrow). Nothing is sent meanwhile; queued commands wait, and a schedule due meanwhile is skipped (from 0.5.12). Prints what it heard (frames and groups, not the ID) |
| `remote save` / `remote cancel` | Keep the remote just heard (stored in the bridge's own flash, used from then on) or drop it |
| `remote forget` | Delete the learned ID; the bridge goes back to HD_Remote_Clone's, if the board has one |
| `help`, `reboot` | |

The shade commands use the same names as HD_Remote_Clone's firmware, and the web page and serial console share one queue.

## Web API

`POST` bodies are form-encoded, and every `POST` must carry the header `X-Shade-Bridge: 1` (the page sends it), or it's refused with `403`. Every request, `GET`s included, must be addressed to the bridge's IP, its hostname, or the hostname with a local suffix (`.local`, `.lan`, `.home`, `.home.arpa`, `.internal`, `.localdomain`); any other `Host` gets `403`. Why: a web page on another site can't add that header without the bridge's permission, which it never gives, and the Host check stops a site from pointing its own name at the bridge (DNS rebinding). Commands are queued and answered with `202` straight away, except while a command is on air: the board can't answer then, so a request waits up to about 1.8 s. The queue holds 16 commands; when it's full, commands get `429`. The page polls `/api/status` every second for the queue and the log.

| Endpoint | Purpose |
|---|---|
| `GET /` | The control page |
| `GET /api/status` | Firmware version, network name (`wifi.host`), bridge clock (`time`, "HH:MM", "" until known) and time zone (`tz`), radio state (`live`, `off`, `no radio`, `no remote ID`), where the remote ID comes from (`remote`: `learned`, `borrowed` or `none`; `remote_learned`: the day, "YYYY-MM-DD" or ""), whether a login is set (`login`; the page footer says "no login set" when not), queue (with the waiting jobs' labels), last-sent positions, Wi-Fi details, activity log |
| `GET /api/groups` | Type (`top-down`, `bottom-up` or `mixed`) and name (`""` if none) per group |
| `GET /api/presets` | Presets: `[{"name":…,"steps":[[mask,pos],…],"time":"22:30","on":true},…]` (`time` is "" with no schedule) |
| `POST /api/grp` | `group=1..4\|all`, `dir=up\|down` (not used by the page) |
| `POST /api/pos` | `group=1..4`, `pos=0..255` |
| `POST /api/preset` | `name=<preset>`: run it |
| `POST /api/preset/save` | `name=<1-24 chars>`, `groups=<1..15>` (group bits), `replace=1` to overwrite. Saves the last-sent positions; refused while the queue is busy or a ticked group's position is unknown |
| `POST /api/preset/delete` | `name=<preset>` (its schedule goes too) |
| `POST /api/preset/schedule` | `name=<preset>`, `time=HH:MM` (empty removes it), `on=1\|0` |
| `POST /api/tz` | `zone=<IANA name>`, e.g. `America/Los_Angeles`; `400` for a zone the bridge doesn't know |
| `POST /api/clear` | Drop queued jobs; the one sending finishes |

Errors come back as `400` (bad request), `404` (no such preset) or `429` (queue full) with `{"ok":false,"error":"..."}`. With a `web pass` set, every route answers `401` until the browser logs in (user `admin`).

## How it works

```
src/main.cpp      serial console, setup and loop
src/net.*         Wi-Fi client, saved settings, mDNS name
src/radio.*       nRF24 sending and listening, as HD_Remote_Clone's rf_tools.cpp; which remote ID
src/remote.*      learning a remote's ID by listening (`remote learn`)
src/txqueue.*     send queue and presets kept in flash
lib/bridgecore/   logic with no Arduino code, tested on the PC: the merge rule, hostname checking, which Host headers are accepted, schedule timing, "one remote heard", group types and names, UTF-8 checking
test/             host tests (`pio test -e native`); GitHub Actions runs them on every push (.github/workflows/host-tests.yml)
scripts/t2_web.py board test over the network: Host and header checks, login; changes nothing, moves no shade
src/schedules.*   preset schedules, time zone, NTP clock
src/version.h     firmware version
src/shadegroups.* each group's type and name, kept in flash
src/web.*         HTTP routes, optional login, Host and header checks
src/page.h        the page: HTML, CSS and script in one string
```

Sending a position takes about 1.8 s on air, and a preset several seconds. The web server and the console run in the same loop, so nothing is sent from inside a request: requests add a job to the queue and return, and the loop sends queued commands one at a time. Each command goes on air exactly as HD_Remote_Clone's `sendGroup()` / `sendPosition()` send it: radio set up, then every phase back to back on ch 33/52/71, each phase starting on 33. The loop waits while a command is on air (up to about 1.8 s), so the page and console pause for that long; between commands, and between a preset's steps, they respond. In dry run nothing waits.

Waiting positions are merged to save air time: groups headed for the same position share one frame, and a newer target for a group replaces one that hasn't been sent. The job being sent is never changed, and nothing merges across a waiting up/down command. Details in [docs/FEATURE_EXPLORATION.md](docs/FEATURE_EXPLORATION.md).

The frame formats and timings come from HD_Remote_Clone's [RF_PROTOCOL.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/RF_PROTOCOL.md) and [FIRMWARE.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FIRMWARE.md):

| Command | Frames (`ID ID MODE GROUP ACTION`) |
|---|---|
| Group up / down | `20 GG A1` / `A2` for 300 ms, then `21` / `22` for 330 ms |
| Position | `50 MM PP` for 1490 ms, then `32 MM PP` for 300 ms (identified by spitcool's research on the Platinum App Bridge; see below) |

`GG` is `01/02/04/08` for groups 1–4 or `FF` for All; `MM` is a group mask; `PP` is the position, 0–255.

## Assumptions and open questions

- **Position is the rail's height** on both shade types: 0 at the bottom, 255 at the top. Every shade in the house, top-down and bottom-up, has been tested, and the page matches how the shades actually look (confirmed by John, 2026-12-10). Earlier evidence: a bottom-up shade in HD_Remote_Clone's test (group 4, 2026-11-18), and Sunset putting top-down groups 1 and 3 where the page draws them (John, 2026-11-26). This answers open item 1 in HD_Remote_Clone's feature ideas.
- **No password by default.** The page is open to anyone on the network until `web pass` is set, and the login travels unencrypted over plain HTTP. The login stays optional, and the page says when none is set (John, 2026-12-09). Other websites opened in a browser on the network are a separate risk: from 0.5.8 they're blocked by the Host check and the required header (see Web API); host-tested and board-tested (2026-12-09).
- **Wi-Fi and the shade radio share 2.4 GHz.** The shades use 2433, 2452 and 2471 MHz, which overlap Wi-Fi channels 6 and 11. In the first test (2026-11-26, Wi-Fi on channel 11) 10 preset runs in a row arrived with Wi-Fi running on the same board. The bridge gets little Wi-Fi traffic beyond the page's own requests (John), so busy Wi-Fi isn't a concern. A miss rate over many more commands hasn't been measured; HD_Remote_Clone saw about 1 miss in 35 group commands without Wi-Fi.

## Next steps

1. Schedules: "around now" (John, 2026-11-27) and the sun trigger. Design in [docs/FEATURE_EXPLORATION.md](docs/FEATURE_EXPLORATION.md#schedules-and-a-sun-trigger).
2. Run the first user test and turn what the tester runs into into page changes: checklist in [docs/FEATURE_EXPLORATION.md](docs/FEATURE_EXPLORATION.md#first-user-test).
3. Measure the miss rate over many more commands.
4. Give the bridge a remote ID of its own, so it doesn't depend on HD_Remote_Clone's firmware having set one up on the board. Learning one from a remote (`remote learn`, serial) works (John, 2026-12-09); it stays part of setup over USB serial, with no button on the page (John, 2026-12-09). Pairing needs IR at each shade from a few inches away, which a bridge fixed in one place can't do; John's idea of learning an ID by listening to a paired remote avoids that, and for a user with no working remote, the original App Bridge paired with a press of the shade's own button instead of IR: [docs/FEATURE_EXPLORATION.md](docs/FEATURE_EXPLORATION.md#clone-id-learn-a-remotes-id-by-listening).
5. Decide what moves into HD_Remote_Clone, and how.

## License

Copyright © 2026 John Price.

Licensed under the GNU General Public License, version 2 or (at your option) any later version (`GPL-2.0-or-later`), the same as HD_Remote_Clone's firmware, so code can move between the two projects. See [LICENSE](LICENSE). Source files carry an `SPDX-License-Identifier` line.

Protocol facts (frame formats and timings) come from HD_Remote_Clone's documentation. The original RF research is Christopher Spitler's [spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf) (docs licensed CC-BY-SA-4.0 OR AGPL-3.0-or-later): it identified the Platinum frames, including the absolute-position frames (`50`/`32`) this bridge sends, and its findings on how the original App Bridge pairs shades are summarised, in our own words, in [docs/FEATURE_EXPLORATION.md](docs/FEATURE_EXPLORATION.md#no-working-remote).
