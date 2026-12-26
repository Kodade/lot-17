# Lot 17

A first-person Unreal Engine 5.9 game about running equipment, building and flipping properties. Start with [the plan](docs/PLAN.md). The first payoff is seeing the lake from a doorway after removing a shed.

## Status

Scaffold, 2026-12-26. The descriptor is hand-written. No map, gameplay or Unreal run yet. M0 starts on the Mac Studio.

## Commands

- `scripts/accept.sh` checks the repo without Unreal. Run it before handoff.
- `scripts/build-mac.sh` packages locally on a configured Mac after M0 supplies the map. See [setup](docs/SETUP.md).

## Working in Unreal

- Own assets under `Content/Lot17/`. Use Git LFS for binary assets. Lock a shared map or asset before editing and unlock it after integration.
- Use real scale. Check the result from the cab and on foot. Save representative screenshots and record the device, settings, resolution and frame times with performance claims.
- Keep soil volume, construction quantities and sale math independently testable. Explain where Keith can change each new control or parameter in the editor.
- Keep downloads, engine files and unverified third-party packs out of Git. Record asset sources in [setup](docs/SETUP.md).
- No inspection or hidden-defect loop. Keep the first build single-player and local.
