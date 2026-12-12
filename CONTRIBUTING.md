# Contributing

Reports and small fixes are welcome. The bridge has been tried in one household so far, so hearing how it goes in yours is the most useful thing you can send, whether it worked or not.

## Reports

[Open an issue](https://github.com/digamesystems/hd-shade-bridge/issues/new/choose); the template asks for the details that help. Especially useful:

- **Another ESP32 board or nRF24 module:** which one, and whether it worked.
- **Other Platinum shades:** the model, and whether the shade stopped where the page drew it.
- **Missed commands:** how many times you tried, and how many times a shade didn't move. "50 tries, no misses" is a good report.
- **Setup that lost you:** the step in [BUILD.md](docs/BUILD.md) where you got stuck, even if you worked it out later.

**Keep your remote ID private.** It's two bytes, written as four hex digits, and anyone nearby who has it could move your shades. The bridge doesn't print it, but HD_Remote_Clone's firmware does: replace it with `xx xx` in anything you post. Take out your Wi-Fi name and password too.

## Small fixes

Typos, unclear instructions and small bugs: send a pull request. For anything bigger, please open an issue first, so you don't put work into something that won't fit.

You don't need any hardware for the docs or for the logic in [lib/bridgecore/](lib/bridgecore/src). With [PlatformIO](https://platformio.org/) and a C++ compiler on your PC (on Windows, MSYS2's g++, for example):

```
pio test -e native     # the logic tests, no board needed
pio run                # check that the firmware builds
```

GitHub runs both on every pull request. [TESTING.md](TESTING.md) covers these and the tests that need a board.

A few things to know:

- **Radio changes start in [HD_Remote_Clone](https://github.com/digamesystems/HD_Remote_Clone).** The bridge sends exactly what that project's firmware sends, so a change to frames, timings or channels goes there first.
- **Logic that doesn't need the board** goes in `lib/bridgecore/`, with a test.
- **Say what you tested.** "Builds, not tried on a board" is fine; the docs only call something working once a test or a person has shown it.
- **Licence:** contributions are under `GPL-2.0-or-later`, like the rest of the code. New source files start with an `SPDX-License-Identifier` line. Credit anything you borrow, with its source and licence.

## Looking for home automation?

For Home Assistant, or a replacement for the original Platinum bridge, see Christopher Spitler's [hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf). This project is staying small.
