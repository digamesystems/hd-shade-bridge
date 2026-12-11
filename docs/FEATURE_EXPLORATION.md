# Feature exploration

Ideas being explored for the bridge, and what's been built of them. Each one says who raised it and when, what it rests on, and what's still unknown. Ideas that prove useful may move into HD_Remote_Clone's [FEATURE_IDEAS.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/FEATURE_IDEAS.md).

**TL;DR (summary checked 2026-12-10)**

| Idea | Built | Decided (John) | Open |
|---|---|---|---|
| [Combine commands](#combine-commands-to-save-air-time) | Yes: waiting positions to the same target share one frame, and a newer target replaces a waiting one. Host-tested, checked on the board, confirmed live by John | Keep merging on | A new target while a shade is moving; masks `0F` and `FF` untried for positions |
| [First user test](#first-user-test) | A checklist of what to watch | — | Results not yet recorded |
| [Schedules and a sun trigger](#schedules-and-a-sun-trigger) | One daily clock time per preset, with NTP and a time zone set from the page. Checked over the API in dry run; page controls confirmed by John | Every preset can be scheduled; clock time first; "around now" later; no follow-up resend; tests use SJC | Not built: "around now", the sun-elevation trigger, learning the threshold. For John: location setup, how the threshold is learned, what happens at sunset |
| [Clone ID](#clone-id-learn-a-remotes-id-by-listening) | Learning over serial: rule host-tested; confirmed working on the board by John (0.5.6, 2026-12-09) | Serial only: part of setup over USB; the learned ID comes first; group commands only. (John sees the bridge with no IR emitter) | Which groups it can move; shared identity; which sources to accept. [No working remote](#no-working-remote): pairing without IR, as the App Bridge did with the shade's button (frame unknown; a test is proposed for HD_Remote_Clone) |
| [Group names and types](#group-names-and-types) | Types (top-down, bottom-up, mixed) and names set over serial, kept in flash (0.5.9). Host-tested; page rendered against a mock API; checked on the board over serial and the API; a mixed group and names on the board's page confirmed by John | Build it; a new board starts mixed; presets and the log don't need the names | A fresh board starting all mixed (deferred) |

## Combine commands to save air time

**Idea (John, 2026-11-25):** where several commands can be sent as one, send one, so the queue finishes sooner.

**Why it matters.** Every position command is about 1.8 s on air (`50` frames for 1490 ms, then `32` frames for 300 ms), and the queue sends one at a time. Setting all four groups one by one takes about 7.2 s; as one command it takes 1.8 s.

**What it rests on.** The absolute-position frames themselves come from Christopher Spitler's research on the Platinum App Bridge ([spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf)). HD_Remote_Clone's shade test of 2026-11-18 ([RF_PROTOCOL.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/RF_PROTOCOL.md#absolute-position-experimental)):

- A position frame's mask bits combine: `06` addresses groups 2 and 3 together.
- Positions are absolute, and each shade travels to the target on its own. So a later target for a group makes an earlier one that hasn't been sent pointless.

One frame carries one position, so only commands with the same target can share a frame.

**Where commands can combine:**

| Case | Example | Result |
|---|---|---|
| Same position, different groups | G2 to 255, then G4 to 255 | one frame, mask `0A`, 255 |
| Same group, newer position | G2 to 100, then G2 to 200 while the first is still waiting | keep only G2 to 200 |
| Overlap | G1+G2 to 100 waiting, then G2 to 200 | G1 to 100, and G2 to 200 |
| Different groups, different positions | G1 to 100, G3 to 50 | no saving: two frames |

**Proposed (Claude), for discussion** (built 2026-11-25; see below):

- **Merge when a command is queued**, only into jobs that are still waiting. The job being sent is never changed.
- **The rule, for a new target (mask, pos):**
  1. Remove its groups from every waiting job with a different position, and drop any job left with no groups.
  2. If a waiting job has the same position, add the new groups to its mask.
  3. Otherwise queue it as a new job.

  Order doesn't matter: groups move independently, and only each group's latest target counts.
- **Queue presets as separate position steps**, so they merge with the rest of the queue too. Preset definitions can also be stored already merged: `bedtime` (`08 255`, then `02 255`) becomes one frame, `0A 255`, which saves 1.8 s. `waketime` and `sunset` have no two steps at the same position. The same saving applies to HD_Remote_Clone's `bedtime`.
- **Don't merge group commands (`20` frames) with position frames.** They're different frame types.
- **Log what was merged**, e.g. "queued: G2 to 255 (joined G4 to 255)", so the activity log still explains what went out on air.
- **The page's progress bar and time estimate** need no change: they read the queue.

**Built (2026-11-25, fw 0.4.0-dryrun):**

- The queue merges positions as above. The rule is `planPosition()` in [lib/bridgecore/src/merge.cpp](../lib/bridgecore/src/merge.cpp), with host tests for each case in the table and the edge cases ([test/test_native_merge](../test/test_native_merge/test_main.cpp), 2026-11-27); `enqueuePos()` in [src/txqueue.cpp](../src/txqueue.cpp) applies its edits to the queue. Checked on the board the same day, in dry run (`radio off`): with G1 to 100 sending, G2 to 200 and G4 to 200 joined into one job; G2 to 50 trimmed it to G4 to 200 and queued G2 to 50; G4 to 50 then replaced G4 to 200 and joined, leaving one job, G2+G4 to 50.
- **Drags snap to whole percentages** (fw 0.5.2, 2026-11-27). Found on the board: a preset of G2 and G4 both showing 63% held positions 161 and 160, so it went out as two frames. Equal-looking shades now get equal positions, and merge. Confirmed by John (2026-11-27): a re-saved preset of two groups at the same percentage "works as expected".
- One addition to the proposed rule: only waiting positions after the last waiting group (up/down) command are touched, so a position never moves past an up/down for the same shade. The page doesn't send group commands, but the serial `grp` does.
- Presets are queued one position per job, so they merge too. A job keeps the preset's name in its label ("Bedtime: G2+G4 to 255") unless it merges with a command from elsewhere.
- The log says what happened: `queued`, `merged … now …`, `trimmed … now …`, `replaced`. The page's Activity card and the serial `queue` command list the waiting jobs.
- Presets saved from the page already store groups at the same position as one step. The three seeded presets are kept as HD_Remote_Clone defines them; queue merging now gives `Bedtime` its one-frame saving anyway.

**Open:**

- **A new target while a shade is moving.** This is untested (HD_Remote_Clone FEATURE_IDEAS, open item 2). Merging doesn't make it more likely, since a running job is never changed, but repeated drags will cause it.
- **Mask `0F` (all four groups) hasn't been tried on its own.** Sums such as `06` worked. `FF` hasn't been tried for positions.

## First user test

**Raised by John (2026-11-26):** hand the page to a first-time user, a household member, with the radio live (fw 0.5.1), and see where they get stuck. The page has so far been tried only by the person who designed it.

**What to watch (Proposed, Claude):**

- **No explanation first.** Does the tester find, unaided, that you drag the rail (or tap where you want it)? Do they read "61%" as the share of the window the fabric covers? This tests the design rule that the page mirrors the shades.
- **The pause while a command is on air.** The page waits about 1.8 s per command (each command goes out as HD_Remote_Clone sends it, phases back to back). Does it look stuck, and do they tap again? Repeats are harmless (a newer target replaces a waiting one), but a "sending…" cue may be needed.
- **Saving a preset.** Ask them to set a couple of shades and save them as a new preset. Watch the group checkboxes and the name field.
- **Edit and delete.** Is the red ✕ mode obvious, and is Done easy to find?
- **Where they get stuck**, in their own words.

**Results:** not yet recorded. Add what the tester ran into here, and the changes that follow from it.

## Schedules and a sun trigger

**Idea (John, 2026-11-27):** run presets on a schedule. Bedtime and Waketime by clock time; Sunset mode when the sun gets low enough to glare through the west-facing windows. John wants to try the options; **nothing is decided** beyond the items marked as his below.

**What John said (2026-11-27):**

- Sunset mode is for cutting glare through the west-facing windows.
- Bedtime and Waketime are tied to clock time.
- Setup must stay simple for a non-technical user.
- **Learning the trigger** (his idea): when someone sets the shades for glare, the time tells the bridge where the sun is, so the threshold can be learned instead of entered.
- **The user's own command wins** (his view at the time): if someone moves a shade after a scheduled preset fires, the schedule's follow-up resend leaves that group alone. Moot since John decided on no resend (below).
- **No replay after a reboot** (his current inclination): a missed event isn't sent late; the bridge waits for the next scheduled change, since people may have used the handheld meanwhile.
- **Decided:** tests use San José International Airport (SJC) as their location, never the house's coordinates. The form-post security fix waits until later (built 2026-12-09, fw 0.5.8: see the README's Web API).

**Decided (John, 2026-11-27):**

- **Every preset can be scheduled.** A schedule is an option on the preset itself, not a separate list; presets saved from the page get it too.
- **Clock time first:** one time per preset, every day, on or off. More times or days of the week can come later.
- **No follow-up resend.** A scheduled preset goes on air exactly as a tap on the page sends it. Each command repeats its frames for about 1.8 s across channels 33/52/71, as HD_Remote_Clone does. If a shade still misses it, the user taps the preset to send it again. The shades can't report back, so this is the simplest way to handle an occasional miss.
- **Later, "around now":** the user runs a preset and indicates that around the current time is when they want the shades to go there, and the bridge records that time. (Claude's note: the same gesture could later record the sun's position instead, for scenes like Sunset; see learning *N* below.)

Claude's notes for the build: store schedules beside the presets, keyed by name, not inside the preset record, whose fixed flash layout would otherwise reset to the defaults and lose saved presets; and put the "does it fire now" logic in `lib/bridgecore` with host tests (midnight, daylight saving, reboots).

**What a schedule needs (Proposed, Claude):**

1. **The time:** the ESP32's NTP client (`configTzTime`) with a POSIX time-zone string such as `PST8PDT,M3.2.0,M11.1.0`, which handles daylight saving. No schedule fires until the time is known after a boot.
2. **The sun's position, computed on the board:** NOAA's solar position formula (about 50 lines, accurate to about a minute) from date, time, latitude and longitude, giving elevation and azimuth. No internet service. It goes in `lib/bridgecore` with host tests at SJC, checked against NOAA's solar calculator for a few dates.
3. **Schedule entries in flash**, stored like the presets: a preset, a trigger (a clock time, or the sun falling below *N*° in the afternoon), days of the week, on/off.
4. **A once-a-minute check.** Each entry fires at most once a day. The sun trigger fires on the afternoon *crossing* below *N* (falling, after solar noon), not on "below *N*", so a reboot in the evening doesn't fire it again.
5. **Not taken (John decided no resend, above):** one resend about a minute later, to cover missed commands (about 1 in 35 on the handheld), skipping any group the user has moved since. Scheduled sends use the same queue, merging and 5 s cap as everything else (the cap: each phase's duration checked at build time, from 0.5.12). Open: whether a resend counts as RF protocol behaviour under the rule in CLAUDE.md (like merging, it chooses which commands to send, not how).
6. **The page shows each entry's next run**, e.g. "Sunset mode: today 3:52 pm": also the easiest check that the time and location are right.

**Sunset mode: trigger on sun elevation (Proposed, Claude).** A fixed offset such as "1 hour before sunset" drifts across the year. Glare starts when the sun gets low enough to reach under the eaves, at roughly the same elevation all year, so the trigger is "run Sunset when the sun falls below *N*° in the afternoon". An azimuth condition could be added if a window proves partly shaded; not needed to start. What happens at sunset itself, if anything, is John's call. It fires on cloudy days too.

**Learning *N* (Proposed, Claude, from John's idea):** start with *N* entered by hand. Then log the sun's elevation and azimuth each time Sunset is run by hand; after several runs, suggest a threshold a few degrees above them (people notice glare after it starts), and let the user accept it. Keep the readings, not just the number. A "learn from now" button is the same thing done once.

**Location setup, kept simple (Proposed, Claude):**

- **Time zone in one tap:** the phone's browser knows it (`Intl.DateTimeFormat().resolvedOptions().timeZone`, e.g. `America/Los_Angeles`); a small table maps it to a POSIX string.
- **Coordinates: two number fields**, with a hint to copy them from a map. Whole degrees are enough (below). Phone geolocation won't work: browsers allow it only on HTTPS pages, and the bridge serves plain HTTP.
- **Later, optional:** an address box that asks OpenStreetMap's free geocoder from the phone's browser, so the bridge never touches the internet. Google's geocoding API was set aside: it needs a key and billing, and the key would sit on a device built from a public repo.
- Serial fallbacks, like the Wi-Fi setup: e.g. `tz America/Los_Angeles`, `loc 37 -122`.

**How rough can the location be?** A simulation in the review chat (simplified NOAA formula, 30 s steps): true location the SJC area (the tests' reference point; see CLAUDE.md), a 15° threshold learned once on 1 December in the bridge's assumed coordinates, then used all year. Minutes from the true 15° crossing (negative = early):

| Bridge assumes | Learned N | 1 Mar | 1 Jun | 1 Sep |
|---|---|---|---|---|
| Exact | 15.0° | 0 min | 0 min | +0.5 min |
| Whole degrees (37, −122) | 15.3° | −0.5 min | −1.5 min | −0.5 min |
| Longitude off by 3.7° | 12.8° | −3 min | −3.5 min | −3.5 min |
| Latitude off by 3.3° | 17.2° | −5.5 min | −16 min | −10.5 min |
| The time zone's city (Los Angeles) | 15.0° | −8 min | −19.5 min | −14 min |

Whole-degree coordinates stay within about 2 minutes; defaulting to the time zone's city drifts by up to 20 minutes by summer, too much for glare. Rerun this as a host test once the bridge has its own sun code.

**Built (2026-11-27, fw 0.5.4): clock-time schedules.** Every preset can have one daily time, on or off, stored beside the presets keyed by name (saved presets kept). Time from NTP in a time zone set from the page in one tap (US and Canadian zones and UTC). When a schedule fires is `bridge::shouldFire()` in [lib/bridgecore/src/schedule.cpp](../lib/bridgecore/src/schedule.cpp), with host tests: it fires when the clock enters its minute, once a day; nothing fires in the first minute after a boot (John's view: no replay); a time repeated when the clocks go back runs once. **No follow-up resend**, as John decided (above). Checked on the handheld over the API in dry run (2026-11-27): the clock matched the PC's, a preset fired in its minute, schedules survived a reboot, and nothing fired after a reboot inside a schedule's minute. The page's controls confirmed by John on PC and phone (2026-11-27). Found by John on the page: the time-zone banner stayed up after the zone was set (its CSS `display:flex` overrode `hidden`); fixed in 0.5.5, checked in a headless-browser render with and without a zone.

**Example presets on a new board (John, 2026-12-10):** keep all three (Bedtime, Waketime, Sunset): they illustrate the idea and are easy to delete. Positions unchanged. Round example times, paused, so a new user's shades never move on their own: Waketime 6:00 AM, Sunset 6:00 PM, Bedtime 10:00 PM. A paused time shows on the page as "⏰ 6:00 AM, paused" (John: keep the "paused" designation); serial and the log say "paused" too. Proposed (Claude), built in 0.5.10: only a board's first boot adds them (`sched::addExampleTimes()`), and existing boards' presets and schedules are untouched. The paused display was checked in a headless-browser render against a mock API (2026-12-10). On the breadboard (2026-12-10): updating to 0.5.10 left its presets and daily schedules unchanged; with Sunset paused over the API, `/api/presets` showed it off, and serial and the log said "paused"; Sunset switched back on afterwards; the board test passed (21 checks). On the board's page, a paused preset's time "looks nice" (John, 2026-12-10). A fresh board, where the example times are added, hasn't been tried (the fresh-board test is deferred).

**Order (Proposed, Claude):** (1) NTP, time zone, clock schedules and "next run" on the page: built in 0.5.4 (above), except that the page shows each preset's daily time, not a "next run"; (2) sun position and the elevation trigger; (3) learning *N*. Each step is useful alone. "Around now" (John's, above) isn't in this list yet.

**Open for John:** the location setup; how *N* is learned; what Sunset mode does at sunset.

Background: the original Platinum App Bridge timed scenes on the bridge itself, with weekday/weekend times and, from 2014, fixed offsets from sunrise or sunset, which reviewers found didn't fit their terrain.

## Clone ID: learn a remote's ID by listening

**Idea (John, 2026-12-09):** the bridge is a wall-powered (USB) device that stays in one place, and it needs a valid remote ID of its own. John is leaning towards a "clone ID" function: the bridge listens to a few commands from a remote that's already paired, copies that remote's ID into its own flash, and uses it from then on. **Nothing is decided.**

**Today.** The bridge borrows the ID that HD_Remote_Clone's firmware stored on the same board (namespace `hd`, key `rid`, read-only), so it only transmits on a board that firmware has set up. See README, next step 4.

**Why it fits (Claude), from HD_Remote_Clone's [RF_PROTOCOL.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/RF_PROTOCOL.md):**

- Platinum frames aren't encrypted. Every one is `ID ID MODE GROUP ACTION` on address `E7E7E7`, ch 33/52/71, so a listening nRF24 can read the ID. HD_Remote_Clone's `id <hex>` exists to copy an original remote's ID "from a sniff", and its firmware has a receive mode.
- **No pairing visit.** Pairing needs IR aimed at each shade's sensor eye from a few inches away (HD_Remote_Clone, 2026-11-12 and 2026-11-15), which a bridge fixed in one place can't do. A copied ID is already paired with the shades its remote controls.
- Position frames work with a handheld-paired ID (HD_Remote_Clone shade test, 2026-11-18), which is what the bridge sends today with the borrowed ID.
- The nRF24 the bridge sends with can also listen.

**User story (Proposed, Claude):**

> I plug in the bridge and open its page. I tap **Learn a remote**, and within 30 seconds I press any group button on my remote near the bridge. The page says "Learned a remote (fingerprint 3F)" and asks me to confirm. From then on, the bridge controls the shades that remote controls.

**Things to design for (Proposed, Claude):**

| Issue | Why it matters | Possible answer |
|---|---|---|
| Picking up the wrong remote | Every Platinum remote uses the same address and channels, so a neighbour's or a second remote pressed during learning could be captured | Learn only in a short window the user starts; require the same ID across many frames of one button press, not a single packet; show the result and ask for confirmation |
| Which groups it can move | The bridge inherits the remote's pairings: if that remote only controls groups 1–2, the page's GRP 3–4 do nothing, and the bridge can't detect that | Say so on the page; optionally note the groups heard while learning. The real check is moving each shade |
| Shared identity | As now, and as the manual's "duplicate remote": the bridge can't be removed from a shade without removing that remote too | Accept it, or later offer an own-ID route, with the ID paired from the handheld (HD_Remote_Clone's `id`, then `pair` at each shade) |
| Where it's stored | The bridge must not write HD_Remote_Clone's `hd` namespace | Its own namespace (e.g. `bridge`/`rid`), used ahead of the borrowed `hd` ID; shown only as a fingerprint, never the ID itself (the repo is public) |
| The RF rule | Listening doesn't change what goes on air, but how the radio is set up to listen should still come from HD_Remote_Clone's receive mode, and the send settings must be restored before every command | `prepare()` already re-applies the send settings before each command; copy the receive setup from HD_Remote_Clone and add it to the RF check |
| Misuse | A page anyone on the LAN can open would become a one-tap way to copy any remote in range, a neighbour's included | Learning only in a short window the user starts; consider requiring the `web pass` login, or a press on the board itself, to start it. Ties in with the form-post security fix (in 0.5.8, board-tested 2026-12-09) |

**Open:**

- What learning should accept as the source. An original Platinum remote is the main case; HD_Remote_Clone's handheld sends the same frames. An original Platinum App Bridge pairs by "room ID", and HD_Remote_Clone hasn't tested position frames with that kind of ID.
- How many remotes a shade can store is unknown (HD_Remote_Clone open item); a copied ID uses no extra slot, an own ID would.
- Whether adding an ID to a shade leaves its existing remotes working hasn't been recorded in a test.

**Decided (John, 2026-12-09), when the build started:**

- **Serial only for now.** Learning starts from the serial console; the page gets no button until the login and form-post security work is done.
- **Serial only, for good (John, 2026-12-09):** with cross-site blocking in place (0.5.8), learning still stays off the page: "We'll save the remote logic for usb serial setup."
- **The learned ID comes first.** With a learned ID and HD_Remote_Clone's borrowed one both on the board, the bridge sends with the learned one; deleting it goes back to the borrowed one.
- **Group commands only.** Learning accepts only group-command frames (`ID ID 20 GG AA`); red-mode presses and other frames don't count.

**Built (2026-12-09, fw 0.5.6): learning over serial.** `remote learn` listens on ch 33 for up to 30 s with HD_Remote_Clone's receive settings (`applyCommon()` + `applyRx()` in its `rf_tools.cpp`); nothing is sent meanwhile, and queued commands wait. The rule for "one remote heard" is `bridge::LearnTally` in [lib/bridgecore/src/learn.cpp](../lib/bridgecore/src/learn.cpp): at least 10 group frames from one ID, and no second ID with half that many (Proposed, Claude: the numbers are a starting point). It ends early 1.5 s after the press once that's met. The result is printed with the groups heard (not the ID), and says if it's the ID already in use; `remote save` keeps it in the bridge's own namespace (`bridge`/`rid`, with the day learned), `remote cancel` drops it, `remote forget` deletes it. `/api/status` and the page footer say where the ID comes from (learned, borrowed or none), never the ID. Evidence: the rule is host-tested (12 tests, [test/test_native_learn](../test/test_native_learn/test_main.cpp)); learning confirmed working on the handheld by John (0.5.6, 2026-12-09: "It works"). For that test, 0.5.6 printed the ID heard on serial so John could check it (his instruction); 0.5.7 removes that again (John, 2026-12-09); flashed the same day, its result not yet seen.

### No working remote

**The case (John, 2026-12-09):** the user has lost their remote, or it's broken and can't send, so there's nothing to learn an ID from. John envisions the bridge with **no IR emitter**, which rules out pairing the way remotes do it.

**Why pairing needs IR today** (HD_Remote_Clone [RF_PROTOCOL.md](https://github.com/digamesystems/HD_Remote_Clone/blob/main/docs/RF_PROTOCOL.md#pairing-group-assignment), sniffed 2026-11-12): the setup frame `ID 30 GG 80` (add; `31` removes) carries the ID and the group, and IR aimed at one shade's sensor eye from a few inches away picks which shade takes it. Remove presses aimed away from every shade changed nothing. HD_Remote_Clone's `pair` pairs its own made-up ID this way, with no original remote (2026-11-12), but it needs IR at each shade.

**How the original App Bridge paired: no IR** (Platinum App Software Guide, Hunter Douglas, © 2014, p. 7):

> Press the "Sync" button on the screen and, within 15 seconds, press the manual control button on the window covering. The shade should move slightly, or "jog," to indicate a successful synchronization.

The guide gives this as the step for every motorized product the app supports; a room holds up to 8 shades of one type, each synced on its own. **John's shades have a manual up/down button on the rail** (John, 2026-12-09), so this route is open in his house.

**What goes on air during Sync is unknown.** From Christopher Spitler's [spitcool/hd-platinum-rf](https://github.com/spitcool/hd-platinum-rf) (`docs/lab-log.md`, 2026-10-24 entries; `docs/rf-protocol.md`; read at commit `fb3e91b`; docs licensed CC-BY-SA-4.0 OR AGPL-3.0-or-later; summarised here in our own words): the App Bridge doesn't talk to shades directly. It sends its own RF mode (250 kbps, around 2440 MHz) to the Platinum Repeater, which contains an nRF24 and relays to the shades. spitcool captured the bridge's Sync packets and made an already-paired shade jog with Sync plus its button; enrolling a new identity didn't jog, and the repeater's shade-facing Sync frame hasn't been captured. Their RF doc lists setup and enrollment among unknown commands.

**Options for a user with no working remote (Proposed, Claude):**

| Option | What the user does | Notes |
|---|---|---|
| A. Require a working remote | Learn its ID (above) | Simplest; covers most users |
| B. Replacement remote | Buy a Platinum remote, pair it to each shade the manual's way (p. 5: setup mode, group key, aim, OPEN), then let the bridge learn it | Only Hunter Douglas's procedure plus listening. Not tried with a new remote |
| C. Separate setup tool | HD_Remote_Clone's handheld pairs a new ID at each shade, then the bridge learns it | Fine for John; unlikely for other users |
| D. IR add-on for setup only | A small IR LED on a cable or plug-in, used once to pair, then put away | Bridge stays IR-free; the sending would copy HD_Remote_Clone's `pair`, IR included, under the RF rule |
| E. Button-press pairing, like the App Bridge | The bridge opens a 15 s window; the user presses each shade's button | No IR and no remote. Needs the frame the shade accepts, which is unknown: see the test below |

Recommended (Claude): A, with B documented for a lost or broken remote; E if the test below works, since it matches the original product's own procedure; D in reserve.

**Proposed test, in HD_Remote_Clone (Claude):** does a shade's button press stand in for the IR? With a made-up ID under HD_Remote_Clone's firmware: (1) `grp N up`, expect nothing; (2) press one shade's button, then send `pair N add` with the IR LED covered or aimed away (also the other order); (3) `grp N up` again. If that shade now moves, a bridge without IR can pair itself with a "press the shade's button within 15 s" step. If not, the Sync frame would have to be captured from a real App Bridge and Repeater. Per the RF rule, the test and any new frame start in HD_Remote_Clone, and are copied here afterwards.

**Open:** the test above; whether John wants it run; how the App Bridge's "room ID" relates to the remote's two ID bytes (HD_Remote_Clone hasn't tested position frames with a room ID).

## Group names and types

**Idea (John, 2026-12-10):** give each group a name, e.g. "bedroom south". Shade types change very rarely, so "it might be best to set them up over serial since we need to use that interface to establish a connection to the network" (John): the serial console is already needed, so no new interface is. Setting up groups is its own task, separate from Wi-Fi. Until 0.5.8 the types were compiled in for John's house, so one firmware file couldn't suit another house; this is the first step towards releasing pre-built firmware.

**Observation (John, 2026-12-10):** nothing in the protocol stops top-down and bottom-up shades being paired to the same group.

**What it rests on.** A position is the rail's height on both types (README, "Assumptions and open questions"), so the type never changes what's sent: only the fabric drawing and the "% covered" figure depend on it. A group holding both types can still be drawn truthfully by its rail alone.

**Proposed (Claude), built as proposed (John, 2026-12-10: "build it, default mixed"):**

- Serial: `groups` lists them; `group <1-4> type top-down|bottom-up|mixed`; `group <1-4> name [text]` (up to 24 printable ASCII characters, blank clears). Kept in flash (`src/shadegroups.*`); the rules for types and names in [lib/bridgecore/src/groups.cpp](../lib/bridgecore/src/groups.cpp), with host tests ([test/test_native_groups](../test/test_native_groups/test_main.cpp), 9 tests).
- **A mixed group** is drawn as its rail only, with the rail's height as its figure ("rail 40%"), in the column, the presets and the save panel.
- **A new board starts with every group mixed** (John's decision). A board that already ran an earlier bridge (presets in flash) keeps the types 0.5.8 had compiled in, so John's page doesn't change on updating.
- **Names** head the group's column, with "GRP n" and the type beneath, and label the save panel's tick boxes. They're inserted as text, never as markup. `/api/groups` returns `name` beside `type`. Presets and the activity log still say G1–G4.

**Built (0.5.9, 2026-12-10), not yet flashed.** Host-tested. The page was rendered in headless Edge against a mock API, with one top-down, one bottom-up and two mixed groups, one with no position yet, and a name holding `<b>`, `&` and quotes: the name showed as plain text, the mixed group showed its rail at "rail 75%", a preset read "G3 rail 25%", and the windows lined up when a name wrapped.

**On the board (breadboard, 2026-12-10):** updating from 0.5.8 kept the types it had (1 and 3 top-down, 2 and 4 bottom-up). Over serial, group 2 was named `Bedroom <south> & "x"`, group 3 set mixed and group 4 top-down: `/api/groups` showed them (the name escaped correctly) and they survived a reboot. `group 9 …`, an unknown type and a 25-character name were refused. The board test (`scripts/t2_web.py`) passed all 21 checks. Settings put back afterwards. On the board's page, a mixed group showed its rail with no fabric, and it looks right, and names show up (John, 2026-12-10).

**Decided (John, 2026-12-10):** presets and the activity log don't need the names; they keep G1–G4.

**Open:** a fresh board starting all mixed: not tried, as it needs a board with no bridge presets (erasing the breadboard would also lose the HD_Remote_Clone ID it borrows); John is leaving it for later (2026-12-10).
