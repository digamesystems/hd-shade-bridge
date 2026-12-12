# Words used here

The terms used in the bridge's docs and on its page. Back to the [README](../README.md).

| Word | Meaning |
|---|---|
| **Platinum** | Hunter Douglas's 2013-era motorized-shade system, before PowerView. Its remotes and shades talk over 2.4 GHz radio and IR |
| **Group** | One of the four groups (GRP 1–4) a Platinum remote controls. Each shade is paired to a group, and one command moves every shade in it |
| **Rail** | The one moving bar on a shade. Its height is what the bridge sets |
| **Top-down / bottom-up** | A top-down shade's fabric hangs from the top of the window down to the rail; a bottom-up shade's rises from the bottom up to the rail. A **mixed** group holds both kinds, and the page draws only its rail |
| **Position** | The rail's height: 0 at the bottom, 255 at the top, on both kinds of shade. The page shows it as a percentage |
| **Preset** | A saved set of positions for some groups, run with one tap. Called a scene on the original App Bridge |
| **Schedule** | A daily time at which a preset runs on its own. **Paused** keeps the time without running it |
| **Remote ID** | The two bytes that identify a remote. A shade obeys group and position commands only from IDs it was paired with, so the bridge sends with the ID of a remote the shades already know. Private: never posted or committed |
| **Frame** | One short radio packet, `ID ID MODE GROUP ACTION`. Each command repeats its frames for a set time across three channels |
| **Queue** | The list of commands waiting to go on air, sent one at a time. **Merging** combines waiting commands that can share a frame |
| **Dry run** | Running without sending, when the bridge has no nRF24 or no remote ID, or after `radio off`: commands go through the real queue with the real frames and timings, but the frames are printed on serial, no shade moves, and the page shows a banner |
| **Serial console** | The text console over the board's USB cable (`pio device monitor`), used for setup |
| **nRF24** | The nRF24L01+ radio module the bridge sends with: the same kind of radio as in the original remote ([RF_PROTOCOL.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/RF_PROTOCOL.md)) |
| **App Bridge** | Hunter Douglas's original Platinum App Bridge, which let a phone app control the shades |
| **HD_Remote_Clone** | The sibling project, an open replacement for the Platinum handheld remote. The bridge sends exactly what its firmware sends |
