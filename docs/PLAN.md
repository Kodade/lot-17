# Lot 17 — build plan

Two-property playtest · December 27, 2026 · Unreal Engine 5.9 · single-player on Mac Studio first

[M6 playtest](M6.md) · [M5 cottage](M5.md) · [M4 sale](M4.md) · [M3 lanai](M3.md) · [Design kit](DESIGN.md) · [M2 shed and lake](M2.md) · [M1 loader and soil](M1.md) · [M0 walkthrough](M0.md) · [Cairn board](https://cairn.kodade.com/projects/38/boards/23)

## The first five minutes

You buy an old Central Florida ranch. Stand at the sliding door. A rusty shed fills the view. Walk outside, get into the compact track loader, drop the bucket and take the shed down. Push the debris aside. Walk back to the exact same spot. There's a lake.

That view is the first reward. You can spend the rest of the flip framing it. Build a deep shaded lanai for entertaining or a smaller one with room for dogs to run. See the consequences from the cab, from inside and in the offers. The ground and the building remember what you did.

**The first complete flip ends at M4.** Target 20–30 minutes with optional help for repeat work. **V1 ends at M6** when you can also build and sell a small house from bare dirt, save midway and replay both properties in a packaged build.

[Purchase](concept/before.png) · [Construction](concept/build.png) · [Sale](concept/after.png) · [Studio setup](SETUP.md)

## What to borrow

| Reference | What to try | What to skip |
|---|---|---|
| [ContractVille](https://store.steampowered.com/app/2698780/) | Own the design and auction the result. | Carrying each board across town. |
| [House Flipper 2](https://store.steampowered.com/app/1190970/) | Immediate feedback on finishes and a matched reveal. | Opaque buyer preferences. |
| [RoadCraft](https://store.steampowered.com/app/2104890/) and [Farming Simulator 25](https://www.farming-simulator.com/newsArticle.php?news_id=569) | Feel earlier passes through the tracks. | A fleet before one machine is fun. |
| [Teardown](https://store.steampowered.com/app/1167630/) | Let impact location change the collapse. | Simulating every object on the street. |

## Scope

| Feature | Decision | First test |
|---|---|---|
| Walk, enter and exit a loader, switch cab and follow views | V1 | M0–M1 |
| Move soil and break up a shed | V1 | M1–M2 |
| Form a pad, pour, set beams, cut rafters and fire a nailer | V1 | M3 |
| Paint, landscape, stage, compare offers and replay | V1 | M4 |
| Foundation to finished standalone house | V1 | M5 |
| Local saves, recovery and packaged play | V1 | M1–M6 |
| Workshop teardown with an excavator, co-op, unrestricted house design | Later | Revisit after both lots work |
| Inspection puzzles and hidden-defect hunts | Excluded | Keith ruled these out |

## Milestones

| ID | Milestone | Depends on | Done when |
|---|---|---|---|
| M0 | Open Lakeview Ranch on Studio | — | Open and reopen the project on the M2 Max. Save the first playable map, walk from the slider to the shed and record a baseline. |
| M1 | Make the loader and dirt feel right | M0 | Move one mound, drive back over it and feel the change. Save and reload without losing soil. |
| M2 | Clear the shed and reveal the lake | M1 | Two approaches bring down the shed differently. The same doorway now frames open water. |
| M3 | Build the timber lanai | M2 | Grade, form, pour, frame and roof either footprint. Hand placement and repeating a bay yield the same result. |
| M4 | Finish the ranch and sell the flip | M3 | Two different yards attract different offers. The player can explain the net result and replay the lot. |
| M5 | Build a house on a vacant lot | M4 | Complete and sell a small house from bare dirt with a choice of orientation and openings. |
| M6 | Play both properties from a clean build | M4, M5 | Both property loops work in a packaged Mac build with measured performance and a clean replay. |

One GitHub issue per milestone. The dependency column shows when work can start. Keep shared level edits sequential. Verify the current milestone before beginning the next one.

### M0 — Open Lakeview Ranch on Studio

Create a scale blockout of the lake, house, doorway, oak and shed. Set the startup map and a walking pawn. Mark the listing and doorway cameras. Record editor and packaged build results separately, including engine, toolchain, resolution and frame times.

**Playtest.** Start a clean checkout with LFS assets present. Package and launch locally on Studio, reach both camera marks and confirm the shed obscures the lake from the doorway.

### M1 — Make the loader and dirt feel right

Enter and exit a compact track loader. Support forward, reverse, skid steering, lift, curl and a follow camera. Prototype a small editable yard with bucket capacity, ground contact, engine load and track marks. Record the feel test before adding more equipment.

**Playtest.** Scoop, carry, spill, dump and backdrag. Check ground plus bucket volume after repeated cycles and a reload. Drive over the changed surface and record cockpit frame times.

### M2 — Clear the shed and reveal the lake

Give the shed breakable sections. Let the loader push the pieces aside, keep the main house intact and capture the opening view. Persist the major pieces and support resetting the lot.

**Playtest.** Drive into the shed from the front and side in separate runs. Verify contact changes the collapse, the doorway sight line clears, settled debris reloads and reset restores the starting view.

### M3 — Build the timber lanai

[Playable controls and results](M3.md) · 6 m wide with a 3 m or 4.5 m projection. Both routes use the same installed prices for this playtest.

Stake two possible depths, grade the selected pad and screed the pour. Set posts and beams, cut and fasten the first rafter and repeat matching work by hand or with a crew. Make each operation visible and audible.

**Playtest.** Build both sizes. Resume halfway through framing, finish each way and compare final quantities, placement and cost. Check the finished view from under the roof.

### M4 — Finish the ranch and sell the flip

Add exterior finishes, landscaping and staging. Show buyer interests before spending. Score the view, shaded space and open lawn from the actual build. Match the original camera for the reveal. Itemize costs, accept an offer and keep a photo.

**Playtest.** Finish compact and deep variants. Compare bids and margins against the worked example, check the same camera before and after, then replay with the previous result saved.

### M5 — Build a house on a vacant lot

Reuse the loader, terrain, framing, finishes and sale. Add foundation, floor, wall assembly, openings, roof, a functional interior layout and a driveway. Stand wall sections and dry in the house. Keep a bounded one-bedroom kit.

**Playtest.** At [Cypress Point](M5.md), start from bare dirt, save mid-build, finish and walk the house, then sell. Rotate the plan in a second run and verify the sight line and offer change.

### M6 — Play both properties from a clean build

Refine cab controls, material scale, transitions, tool audio and lighting. Test controls, save recovery and fresh starts with another player. Record any missed performance targets and the settings used.

**Playtest.** See [Studio results and the second-player checklist](M6.md). On Studio package from a clean checkout. Play both lots, compare the high-load scenes with M0, verify the save and sale history, and collect a second player's observations. Keep distribution private.

## Decisions to test while playing

**Would you take another pass?** At M1, spend five minutes with one mound and no score. If the bucket cuts through dirt without resistance, the tracks float or a player struggles to judge depth, fix that before adding machines. Try a side angle as well as the cab. Watch for the player voluntarily smoothing the pad.

**When does hand work get old?** At M3, make one rafter from a blank, mark it, cut it, set it and fasten it. Offer to repeat the finished piece. Keep hand placement available. Ask where a second player first wanted help. Set crew speed and cost after this test.

**Can you predict the winning bid?** At M4, one buyer values open lawn and another wants shaded dining with a lake view. Disclose those wishes before spending. Use actual open area, shaded area and clear camera sight lines in the bid breakdown. Let the player decline an offer, change the build and list again.

| Example game dollars | Compact | Deep |
|---|---:|---:|
| Purchase | 180,000 | 180,000 |
| Exterior and yard | 25,000 | 25,000 |
| Equipment | 2,000 | 2,000 |
| Lanai | 18,000 | 27,000 |
| Best offer | 251,000 | 258,000 |
| Net | 26,000 | 24,000 |

These fictional values are a test case. The higher sale can leave less profit. Save a matched before and after pair and let the player visit the completed house before resetting the lot.

## Technical approach

- **World.** One property per map under `Content/Lot17/Maps/`. Use centimeters in Unreal. Keep house components modular and save transforms for the listing cameras. Begin with plain geometry at real dimensions. Add materials where you can see and touch them first.
- **Machine and yard.** A 16.2 × 10.8 m practice area fits between the house, shed and palms. The cutting edge samples a 10 cm grid at 60 simulation steps per second. Subtract only what fits and leave overflow on the ground. Dump from stored volume. Sample the same surface for contact and rendering. M1 updates one small mesh. Split it into tiles before expanding the yard.
- **Rendering.** Test software Lumen for the house and direct shadows on the yard. [Epic documents limits on dynamic meshes](https://dev.epicgames.com/documentation/unreal-engine/geometry-scripting-users-guide-in-unreal-engine). Watch the seam where movable soil meets static scenery. Use [Chaos](https://dev.epicgames.com/documentation/unreal-engine/destruction-overview) for shed panels and posts. Settle small debris quickly.
- **Tools.** The walking pawn, input and route test are native C++ so the test can exercise the same pawn as the player. The level owns the camera marks. Try Blueprints for assembly and interactions. Keep numerical rules separate. Avoid third-party runtime plugins until a measured problem justifies one.
- **Sound and materials.** Distinguish idle, hydraulic load, track contact, the scrape of an empty bucket and the thud of a full one. Check wood grain, tool wear, wet concrete, shadows and scale from the player's viewpoint.

### Save model

A versioned local save identifies the property and run. Stable IDs identify pieces and materials across restarts. Store yard changes, carried soil, vehicle pose, major debris, assembly state, finish choices and a ledger in integer cents. Derive offers from the current state. Record a completed sale once, with its photos. Keep the album when replaying a fresh lot. Test interruption during saves and reject unsupported versions without overwriting them.

## Acceptance and handoff

Run `scripts/accept.sh` on every change. It checks the repository only. Add focused automated tests with each system, starting with bucket volume and save round trips, then assembly quantities, sale math and replay. A green repository check alone cannot close a gameplay milestone.

On Studio use [the setup guide](SETUP.md) and the playtest under each milestone. Record hardware, engine version, resolution, quality settings, typical frame time and worst hitch. Compare the same camera path before and after changes. Test at 1080p, aim for 60 fps in the cab and first demonstrate sustained 30 fps in the demanding scene. These are proposed targets, not measured results. Capture the loader at work, shed impact and finished doorway view. If the look or handling falls short, record what failed before expanding the map.

Keep the game private while learning. Title, distribution and licensing remain open. Release and publication are separate decisions.
