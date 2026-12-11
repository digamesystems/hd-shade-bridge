# Clone ID: learn a remote's ID by listening

Part of [Feature exploration](../FEATURE_EXPLORATION.md): ideas for the bridge, and what has been built of them.

**Idea (John, 2026-12-09):** the bridge is a wall-powered (USB) device that stays in one place, and it needs a valid remote ID of its own. John is leaning towards a "clone ID" function: the bridge listens to a few commands from a remote that's already paired, copies that remote's ID into its own flash, and uses it from then on. **Nothing is decided.**

**Before 0.5.6.** The bridge borrowed the ID that HD_Remote_Clone's firmware stored on the same board (namespace `hd`, key `rid`, read-only), so it only transmitted on a board that firmware had set up. It still does when no ID has been learned.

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

**Built (2026-12-09, fw 0.5.6): learning over serial.** `remote learn` listens on ch 33 for up to 30 s with HD_Remote_Clone's receive settings (`applyCommon()` + `applyRx()` in its `rf_tools.cpp`); nothing is sent meanwhile, and queued commands wait. The rule for "one remote heard" is `bridge::LearnTally` in [lib/bridgecore/src/learn.cpp](../../lib/bridgecore/src/learn.cpp): at least 10 group frames from one ID, and no second ID with half that many (Proposed, Claude: the numbers are a starting point). It ends early 1.5 s after the press once that's met. The result is printed with the groups heard (not the ID), and says if it's the ID already in use; `remote save` keeps it in the bridge's own namespace (`bridge`/`rid`, with the day learned), `remote cancel` drops it, `remote forget` deletes it. `/api/status` and the page footer say where the ID comes from (learned, borrowed or none), never the ID. Evidence: the rule is host-tested (12 tests, [test/test_native_learn](../../test/test_native_learn/test_main.cpp)); learning confirmed working on the handheld by John (0.5.6, 2026-12-09: "It works"). For that test, 0.5.6 printed the ID heard on serial so John could check it (his instruction); 0.5.7 removes that again (John, 2026-12-09); flashed the same day, its result not yet seen.

## No working remote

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
