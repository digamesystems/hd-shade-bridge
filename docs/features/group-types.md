# Group names and types

Part of [Feature exploration](../FEATURE_EXPLORATION.md): ideas for the bridge, and what has been built of them.

**Idea (John, 2026-12-10):** give each group a name, e.g. "bedroom south". Shade types change very rarely, so "it might be best to set them up over serial since we need to use that interface to establish a connection to the network" (John): the serial console is already needed, so no new interface is. Setting up groups is its own task, separate from Wi-Fi. Until 0.5.8 the types were compiled in for John's house, so one firmware file couldn't suit another house; this is the first step towards releasing pre-built firmware.

**Observation (John, 2026-12-10):** nothing in the protocol stops top-down and bottom-up shades being paired to the same group.

**What it rests on.** A position is the rail's height on both types ([FIRMWARE.md](../FIRMWARE.md#what-it-relies-on)), so the type never changes what's sent: only the fabric drawing and the "% covered" figure depend on it. A group holding both types can still be drawn truthfully by its rail alone.

**Proposed (Claude), built as proposed (John, 2026-12-10: "build it, default mixed"):**

- Serial: `groups` lists them; `group <1-4> type top-down|bottom-up|mixed`; `group <1-4> name [text]` (up to 24 printable ASCII characters, blank clears). Kept in flash (`src/shadegroups.*`); the rules for types and names in [lib/bridgecore/src/groups.cpp](../../lib/bridgecore/src/groups.cpp), with host tests ([test/test_native_groups](../../test/test_native_groups/test_main.cpp), 9 tests).
- **A mixed group** is drawn as its rail only, with the rail's height as its figure ("rail 40%"), in the column, the presets and the save panel.
- **A new board starts with every group mixed** (John's decision). A board that already ran an earlier bridge (presets in flash) keeps the types 0.5.8 had compiled in, so John's page doesn't change on updating.
- **Names** head the group's column, with "GRP n" and the type beneath, and label the save panel's tick boxes. They're inserted as text, never as markup. `/api/groups` returns `name` beside `type`. Presets and the activity log still say G1–G4.

**Built (0.5.9, 2026-12-10), not yet flashed.** Host-tested. The page was rendered in headless Edge against a mock API, with one top-down, one bottom-up and two mixed groups, one with no position yet, and a name holding `<b>`, `&` and quotes: the name showed as plain text, the mixed group showed its rail at "rail 75%", a preset read "G3 rail 25%", and the windows lined up when a name wrapped.

**On the board (breadboard, 2026-12-10):** updating from 0.5.8 kept the types it had (1 and 3 top-down, 2 and 4 bottom-up). Over serial, group 2 was named `Bedroom <south> & "x"`, group 3 set mixed and group 4 top-down: `/api/groups` showed them (the name escaped correctly) and they survived a reboot. `group 9 …`, an unknown type and a 25-character name were refused. The board test (`scripts/t2_web.py`) passed all 21 checks. Settings put back afterwards. On the board's page, a mixed group showed its rail with no fabric, and it looks right, and names show up (John, 2026-12-10).

**Decided (John, 2026-12-10):** presets and the activity log don't need the names; they keep G1–G4.

**Open:** a fresh board starting all mixed: not tried, as it needs a board with no bridge presets (erasing the breadboard would also lose the HD_Remote_Clone ID it borrows); John is leaving it for later (2026-12-10).
