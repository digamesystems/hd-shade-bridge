# Firmware: serial commands, Web API and how it works

Reference for the bridge's firmware: what it runs on, its serial console, its JSON API, and how it sends. To build one, see [BUILD.md](BUILD.md); to use the page, [USING.md](USING.md). The name and role match HD_Remote_Clone's [FIRMWARE.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FIRMWARE.md).

## Hardware

Any ESP32 dev board with Wi-Fi works for the dry run. This one is developed on an ESP32-DevKitC-style board (ESP32-D0WDQ6, 4 MB flash, CP2102 USB-serial) using PlatformIO's `esp32dev` profile.

To send for real, it needs an nRF24L01+ on VSPI with CE on GPIO 17 and CSN on GPIO 5, as on HD_Remote_Clone's breadboard and handheld PCB (see that project's [WIRING.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/WIRING.md) and [pin map](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FIRMWARE.md#pin-map)), and a remote ID paired with the shades. The bridge can learn one by listening to a paired remote (`remote learn` on serial: press a group button and an arrow near the bridge, then `remote save`); it keeps that ID in its own flash and never prints or serves it. Without one, it borrows the ID that HD_Remote_Clone's firmware keeps in the board's flash (read only), so the other easy way to try it is to flash it onto one of HD_Remote_Clone's boards: `pio run -t upload --upload-port COMx`. HD_Remote_Clone's own firmware goes back on with its `pio run -e handheld -t upload`, and its saved settings are untouched. GPIO 4, the IR LED driver on those boards, is held low.

After setup the board needs only USB power: a phone charger will do. The serial console is only for setup (`wifi …`, `web pass`, `name`, `group …`, `remote learn`), `radio on|off`, and watching frames go out. Keep it off batteries: Wi-Fi is always on, which would drain a battery in about a day. The ESP32 only joins **2.4 GHz** Wi-Fi.

## Serial commands

115200 baud (`pio device monitor`).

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

Errors come back as `400` (bad request), `404` (no such preset) or `429` (queue full) with `{"ok":false,"error":"..."}`. With a `web pass` set, every route answers `401` until the browser logs in (user `admin`). Text the bridge didn't write, such as a Wi-Fi network's name, is sent with any bytes that aren't valid UTF-8 replaced by U+FFFD (from 0.5.12).

## How it works

```
src/main.cpp      serial console, setup and loop
src/net.*         Wi-Fi client, saved settings, mDNS name
src/radio.*       nRF24 sending and listening, as HD_Remote_Clone's rf_tools.cpp; which remote ID
src/remote.*      learning a remote's ID by listening (`remote learn`)
src/txqueue.*     send queue and presets kept in flash
src/schedules.*   preset schedules, time zone, NTP clock
src/shadegroups.* each group's type and name, kept in flash
src/web.*         HTTP routes, optional login, Host and header checks
src/page.h        the page: HTML, CSS and script in one string
src/version.h     firmware version
lib/bridgecore/   logic with no Arduino code, tested on the PC: the merge rule, hostname checking, which Host headers are accepted, schedule timing, "one remote heard", group types and names, UTF-8 checking
test/             host tests (see TESTING.md)
scripts/t2_web.py board test over the network (see TESTING.md)
```

Sending a position takes about 1.8 s on air, and a preset several seconds. The web server and the console run in the same loop, so nothing is sent from inside a request: requests add a job to the queue and return, and the loop sends queued commands one at a time. Each command goes on air exactly as HD_Remote_Clone's `sendGroup()` / `sendPosition()` send it: radio set up, then every phase back to back on ch 33/52/71, each phase starting on 33. The loop waits while a command is on air (up to about 1.8 s), so the page and console pause for that long; between commands, and between a preset's steps, they respond. In dry run nothing waits.

Waiting positions are merged to save air time: groups headed for the same position share one frame, and a newer target for a group replaces one that hasn't been sent. The job being sent is never changed, and nothing merges across a waiting up/down command. Details in [features/merging.md](features/merging.md).

The frame formats and timings come from HD_Remote_Clone's [RF_PROTOCOL.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/RF_PROTOCOL.md) and [FIRMWARE.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FIRMWARE.md):

| Command | Frames (`ID ID MODE GROUP ACTION`) |
|---|---|
| Group up / down | `20 GG A1` / `A2` for 300 ms, then `21` / `22` for 330 ms |
| Position | `50 MM PP` for 1490 ms, then `32 MM PP` for 300 ms (identified by Christopher Spitler's research on the Platinum App Bridge, [spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf); see the README's credits) |

`GG` is `01/02/04/08` for groups 1–4 or `FF` for All; `MM` is a group mask; `PP` is the position, 0–255. Each phase is within HD_Remote_Clone's 5 s cap on a single send; the build checks the timings against it (from 0.5.12).

## What it relies on

- **Position is the rail's height** on both shade types: 0 at the bottom, 255 at the top. Every shade in the house, top-down and bottom-up, has been tested, and the page matches how the shades actually look (confirmed by John, 2026-12-10). Earlier evidence: a bottom-up shade in HD_Remote_Clone's test (group 4, 2026-11-18), and Sunset putting top-down groups 1 and 3 where the page draws them (John, 2026-11-26). This answers open item 1 in HD_Remote_Clone's feature ideas.
- **No password by default.** The page is open to anyone on the network until `web pass` is set, and the login travels unencrypted over plain HTTP. The login stays optional, and the page says when none is set (John, 2026-12-09). Other websites opened in a browser on the network are a separate risk: from 0.5.8 they're blocked by the Host check and the required header (see [Web API](#web-api)); host-tested and board-tested (2026-12-09).
- **Wi-Fi and the shade radio share 2.4 GHz.** The shades use 2433, 2452 and 2471 MHz, which overlap Wi-Fi channels 6 and 11. In the first test (2026-11-26, Wi-Fi on channel 11) 10 preset runs in a row arrived with Wi-Fi running on the same board. No misses seen so far, with good Wi-Fi signal (John, 2026-12-10). Each command repeats its frame hundreds of times across three channels, so a brief burst of Wi-Fi traffic is unlikely to wipe out all of them (Proposed, Claude). The miss rate hasn't been measured; HD_Remote_Clone saw about 1 miss in 35 group commands without Wi-Fi.
