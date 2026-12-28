# Lot 17

A first-person Unreal Engine 5.9 game about running equipment, building and flipping properties. Start with [the plan](docs/PLAN.md). The first payoff is seeing the lake from a doorway after removing a shed.

## Status

Press N twice on foot to travel between Lakeview Ranch and Cypress Point. Each property has its own checkpoints and sale records. See [M6 polish and Studio results](docs/M6.md), [M5 cottage](docs/M5.md), [M4 sale](docs/M4.md), [M3 construction](docs/M3.md), [design kit](docs/DESIGN.md), [M2 demolition](docs/M2.md), [M1 controls](docs/M1.md), [M0 checks](docs/M0.md) and the [Cairn board](https://cairn.kodade.com/projects/38/boards/23). Use Cairn for tracking. Keep second-player observations separate from automated results.

## Commands

- `scripts/accept.sh` checks the repo without Unreal. Run it before handoff.
- `scripts/test-soil.sh` builds and tests the standalone C++ soil model. Run it with the repository checks.
- `scripts/test-lanai.sh` checks construction quantities, sequence and costs.
- `scripts/test-flip.sh` checks both buyers, costs, sight lines and margins.
- `scripts/test-cottage.sh` checks the new construction sequence, grading and offers.
- `scripts/editor-mac.sh` compiles the editor module and opens the project on Studio.
- `scripts/build-mac.sh` packages locally on a configured Mac. See [setup](docs/SETUP.md).
- The six game routes use `-Lot17WalkTest`, `-Lot17LoaderTest`, `-Lot17ShedTest`, `-Lot17LanaiTest`, `-Lot17SaleTest -Lot17FullFlip` and `-Lot17HouseTest` separately. Require the matching PASS marker in each log.

## Working in Unreal

- Own assets under `Content/Lot17/`. Use Git LFS for binary assets. Lock a shared map or asset before editing and unlock it after integration.
- Use real scale. Check the result from the cab and on foot. Save representative screenshots and record the device, settings, resolution and frame times with performance claims.
- Keep soil volume, construction quantities and sale math independently testable. Explain where Keith can change each new control or parameter in the editor.
- Keep downloads, engine files and unverified third-party packs out of Git. Record asset sources in [setup](docs/SETUP.md).
- No inspection or hidden-defect loop. Keep the first build single-player and local.
