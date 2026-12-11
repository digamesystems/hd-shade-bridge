# Schedules and a sun trigger

Part of [Feature exploration](../FEATURE_EXPLORATION.md): ideas for the bridge, and what has been built of them.

**Idea (John, 2026-11-27):** run presets on a schedule. Bedtime and Waketime by clock time; Sunset mode when the sun gets low enough to glare through the west-facing windows. John wants to try the options; **nothing is decided** beyond the items marked as his below.

**What John said (2026-11-27):**

- Sunset mode is for cutting glare through the west-facing windows.
- Bedtime and Waketime are tied to clock time.
- Setup must stay simple for a non-technical user.
- **Learning the trigger** (his idea): when someone sets the shades for glare, the time tells the bridge where the sun is, so the threshold can be learned instead of entered.
- **The user's own command wins** (his view at the time): if someone moves a shade after a scheduled preset fires, the schedule's follow-up resend leaves that group alone. Moot since John decided on no resend (below).
- **No replay after a reboot** (his current inclination): a missed event isn't sent late; the bridge waits for the next scheduled change, since people may have used the handheld meanwhile.
- **Decided:** tests use San José International Airport (SJC) as their location, never the house's coordinates. The form-post security fix waits until later (built 2026-12-09, fw 0.5.8: see [FIRMWARE.md](../FIRMWARE.md#web-api)).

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

**Built (2026-11-27, fw 0.5.4): clock-time schedules.** Every preset can have one daily time, on or off, stored beside the presets keyed by name (saved presets kept). Time from NTP in a time zone set from the page in one tap (US and Canadian zones and UTC). When a schedule fires is `bridge::shouldFire()` in [lib/bridgecore/src/schedule.cpp](../../lib/bridgecore/src/schedule.cpp), with host tests: it fires when the clock enters its minute, once a day; nothing fires in the first minute after a boot (John's view: no replay); a time repeated when the clocks go back runs once. **No follow-up resend**, as John decided (above). Checked on the handheld over the API in dry run (2026-11-27): the clock matched the PC's, a preset fired in its minute, schedules survived a reboot, and nothing fired after a reboot inside a schedule's minute. The page's controls confirmed by John on PC and phone (2026-11-27). Found by John on the page: the time-zone banner stayed up after the zone was set (its CSS `display:flex` overrode `hidden`); fixed in 0.5.5, checked in a headless-browser render with and without a zone.

**Example presets on a new board (John, 2026-12-10):** keep all three (Bedtime, Waketime, Sunset): they illustrate the idea and are easy to delete. Positions unchanged. Round example times, paused, so a new user's shades never move on their own: Waketime 6:00 AM, Sunset 6:00 PM, Bedtime 10:00 PM. A paused time shows on the page as "⏰ 6:00 AM, paused" (John: keep the "paused" designation); serial and the log say "paused" too. Proposed (Claude), built in 0.5.10: only a board's first boot adds them (`sched::addExampleTimes()`), and existing boards' presets and schedules are untouched. The paused display was checked in a headless-browser render against a mock API (2026-12-10). On the breadboard (2026-12-10): updating to 0.5.10 left its presets and daily schedules unchanged; with Sunset paused over the API, `/api/presets` showed it off, and serial and the log said "paused"; Sunset switched back on afterwards; the board test passed (21 checks). On the board's page, a paused preset's time "looks nice" (John, 2026-12-10). A fresh board, where the example times are added, hasn't been tried (the fresh-board test is deferred).

**Order (Proposed, Claude):** (1) NTP, time zone, clock schedules and "next run" on the page: built in 0.5.4 (above), except that the page shows each preset's daily time, not a "next run"; (2) sun position and the elevation trigger; (3) learning *N*. Each step is useful alone. "Around now" (John's, above) isn't in this list yet.

**Open for John:** the location setup; how *N* is learned; what Sunset mode does at sunset.

Background: the original Platinum App Bridge timed scenes on the bridge itself, with weekday/weekend times and, from 2014, fixed offsets from sunrise or sunset, which reviewers found didn't fit their terrain.
