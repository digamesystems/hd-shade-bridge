# Build your own

> **TL;DR:** an ESP32 dev board, an nRF24L01+ module, a capacitor and eight jumper wires make a bridge: a page on your home Wi-Fi that sets your Platinum shades' positions and runs presets. You need a working Platinum remote, already paired to your shades, for the bridge to learn its ID. This is a personal experiment tested in one household. For a full replacement of the original Platinum bridge, network protocol and home-automation integration included, follow Christopher Spitler's [hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf) gateway instead.

This page is the short path. What the bridge does and why is in the [README](../README.md). The radio wiring comes from [HD_Remote_Clone](https://github.com/digamesystems/HD_Remote_Clone), the open replacement for the Platinum handheld remote: the bridge uses the same pins, so its breadboard minus the IR and button parts is a bridge.

**How far this is proven (2026-12-10):** the bridge has sent to shades, and learned a remote's ID, on HD_Remote_Clone's handheld PCB (John, 2026-11-26 and 2026-12-09). On the build below (an ESP32 dev board on a screw-terminal breakout, the nRF24 module on female-to-male jumpers, no capacitor: HD_Remote_Clone's old breadboard with its IR parts removed), John reports it works fine (2026-12-10). Other boards and modules haven't been tried; reports are welcome.

## Before you start

- **Shades:** Hunter Douglas shades with **Platinum Technology** (the 2013-era system, before PowerView). Tested on one household's top-down and bottom-up shades (one moving rail each), battery models converted to DC power. Other Platinum shades haven't been tried.
- **A working remote, paired to your shades.** The bridge has no IR, so it can't pair with a shade itself. It learns the ID of a remote you already use, and then moves the groups that remote is paired to.
- **Wi-Fi:** 2.4 GHz. The bridge needs internet access only for the clock (NTP), which schedules use.
- **Skills:** jumper wiring and [PlatformIO](https://platformio.org/). Soldering is optional (the capacitor).

## Parts

| Part | Qty | Notes |
|---|---|---|
| ESP32-DevKitC (ESP32-WROOM-32) | 1 | Not a WROVER board: WROVER modules use GPIO 16/17 for PSRAM, and GPIO 17 drives the radio here |
| nRF24L01+ module, 2×4 header, PCB antenna | 1 | Cheap modules are often clones, and some don't work. I found these to work pretty well: [nRF24 module from Amazon](https://www.amazon.com/dp/B0DTHPTV9F) |
| 10 µF capacitor | 1 | Across the module's VCC and GND. Recommended: it steadies the module's supply. The author's breadboard worked without one (John, 2026-12-10), but other boards and modules may not |
| Jumper wires | 8 | 7 if you leave IRQ off. Female-to-female from the module straight to the dev board's pins, or female-to-male into a screw-terminal breakout board for the ESP32 (the author's build). The module's header doesn't plug into a breadboard |
| USB cable, and a USB power supply | 1 each | A phone charger is fine once it's set up |

<img src="images/bridge-build.jpg" width="450" alt="The author's bridge: an ESP32 dev board on a blue screw-terminal breakout board, powered over USB-C, with an nRF24L01+ module (PCB antenna) hanging from eight coloured female-to-male jumper wires screwed into the breakout's terminals; no capacitor">

The author's bridge: an ESP32 dev board on a screw-terminal breakout, with the nRF24 module on female-to-male jumpers and no capacitor.

No resistors, IR LED or buttons are needed: on HD_Remote_Clone's breadboard those are for its IR and its keys.

## Wiring

Follow HD_Remote_Clone's [WIRING.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/WIRING.md): the module's pinout, a multimeter check before powering it, and the table of connections. In short:

| nRF24 | ESP32 |
|---|---|
| GND | GND |
| VCC | **3V3** (never 5 V: it can destroy the module) |
| CE | GPIO 17 |
| CSN | GPIO 5 |
| SCK | GPIO 18 |
| MOSI | GPIO 23 |
| MISO | GPIO 19 |
| IRQ | GPIO 16, or leave it off (unused) |

Recommended: solder or clip the 10 µF capacitor across VCC and GND at the module, stripe (−) to GND. Keep the wires short (under about 15 cm).

## Flash the firmware

```
git clone https://github.com/digamesystems/hd-shade-bridge.git
cd hd-shade-bridge
pio run -t upload --upload-port COMx
pio device monitor -p COMx
```

Use your board's port (`COM5`, `/dev/ttyUSB0`, …); `platformio.ini` names the author's. The console runs at 115200 baud. Type `help` for the commands.

Type `radio`. It should say `no remote ID` at this point. `no radio` means the ESP32 can't see the module: check the wiring and the capacitor.

## Join your Wi-Fi

```
wifi scan
wifi ssid <your network>
wifi pass <your password>
wifi connect
```

The board prints its address when it connects, and remembers the network. `http://shade-bridge.local/` usually works too (some Android phones don't resolve `.local` names). A DHCP reservation on your router keeps the address fixed. To run more than one bridge, give each its own name with `name <hostname>` and `reboot`.

## Set up your groups

The page draws each group as top-down (fabric hanging from the top), bottom-up (fabric rising from the bottom) or mixed. A new bridge starts with every group mixed: it shows only the rail and its height, which is right whatever shades the group holds. Tell it what each group is, and give it a name if you like:

```
group 1 type top-down
group 2 type bottom-up
group 2 name bedroom south
groups
```

Leave a group `mixed` if it holds both kinds. The type only changes the drawing: what's sent is the rail's height either way. Reload the page to see the changes. This is separate from Wi-Fi: you can do it, or change it, any time.

## Learn your remote's ID

1. Hold your remote near the bridge.
2. Type `remote learn`. The bridge listens for 30 s.
3. Press a group button on the remote (its light shows green), then an arrow. The shades in that group will move as usual.
4. The bridge prints what it heard (the groups, never the ID). If it heard one remote, type `remote save`.

`radio` should now say `live`. The ID stays in the bridge's flash and is never shown or served. The bridge can move only the groups that remote is paired to.

## Use it

Open the page in a phone or computer browser on the same network. Drag a group's fabric to where you want the rail, and let go: the shade goes there in about 2 s. Save the positions you like as presets, and give a preset a daily time under **Edit** (the page asks for your time zone the first time). Everything on the page is described in [USING.md](USING.md).

The first boot adds three example presets from the author's house: Waketime, Sunset and Bedtime. Each comes with a daily time (6:00 AM, 6:00 PM, 10:00 PM) that's **paused**, so nothing moves on its own; tick **Daily** under **Edit** to switch one on. They move groups 1 to 4 to the author's positions: change, replace or delete them.

**Optional:** `web pass <password>` puts a login on the page (user `admin`). Without one, anyone on your network can use it. It's plain HTTP either way.

## What to expect

- **The page shows the positions it sent,** not where the shades are: they don't report back. Move a shade with the remote, and the page won't know.
- **No up/down arrows:** the page offers only positions it can draw. Your remote still works as before.
- **The page pauses for about 2 s** a command (1.8 s of it on air); a preset takes several seconds.
- **No home-automation integration.** See Christopher Spitler's [hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf) for that.

## If it doesn't work

| Symptom | Try |
|---|---|
| `radio` says `no radio` | Check the wiring (CE 17, CSN 5) and the 10 µF capacitor, keep wires short, try another module |
| `remote learn` hears nothing, or not in group mode | Hold the remote closer, and press a group button (green light) before the arrow. In red (IR) mode, with no group selected, the remote sends no group command |
| A shade doesn't move | The remote you learned isn't paired to that shade's group, or the module doesn't transmit (`radio` only shows that the ESP32 can talk to it). Try another module |
| The page won't load | Use the IP address from `wifi status`. The page answers only to its own IP or name, so a name your router made up for it may get `403` |

Questions and reports are welcome, including "it worked": see [CONTRIBUTING.md](../CONTRIBUTING.md). Remove your remote ID from anything you post.

## Credits

The radio frames are the ones HD_Remote_Clone's firmware sends, from its [RF_PROTOCOL.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/RF_PROTOCOL.md). The position frames were identified by Christopher Spitler's research in [spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf): `docs/rf-protocol.md`, "Position packets correlated with original-bridge commands — 2026-10-23", read at commit `fb3e91b`. What this page says about his gateway is summarised, in our own words, from that project's `README.md` and `firmware/esp32_gateway/docs/http-api.md` at the same commit. Its docs are licensed CC-BY-SA-4.0 OR AGPL-3.0-or-later; nothing of its text is copied here. Wiring: HD_Remote_Clone's [WIRING.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/WIRING.md).
