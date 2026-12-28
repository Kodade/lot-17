# Working on Studio

## Walk the lot

Use **WASD** to walk and the **mouse** to look around. The game starts just inside the sliding door. Walk out onto the path. Turn left before the shed, pass under the oak and walk out toward the lake. Turn around to see the house from the listing side. Quit the Mac app with **⌘Q**. In the editor, press **Esc** to end play.

Press **E** from the doorway to jump into the loader or walk out and turn right to find it. [Try the first scoop](M1.md) or [hit the shed](M2.md). When the pieces settle, press **B** to [build the lanai](M3.md). Press **F** after the roof goes on to [finish and sell the ranch](M4.md). The loader can leave the dirt pad. Soil transfer stays on the pad. The house interior is a placeholder.

Press **N** twice on foot to change properties. At [Cypress Point](M5.md), build a 72 m² cottage and test both living room views. Save with **K** before switching. Return to the property, enter with **E** and load with **L**.

## First launch from source

1. From the project root, run `git lfs install --local` and `git lfs pull`. A clean Git checkout with only pointers cannot load the map. Verify with `git lfs fsck`.
2. Install Unreal Engine 5.9 and a compatible Xcode with the Metal toolchain. Check `xcodebuild -version`, `xcode-select -p` and `xcrun -find metal`. Compare against [Epic's Mac requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine). Set `UE_ROOT` if the editor lives outside `/Users/Shared/Epic Games/UE_5.9`.
3. Run `scripts/editor-mac.sh` to compile the game module and open the level. Press Play. Use `scripts/editor-mac.sh -game` for a standalone game window. If a second Unreal project already uses the editor's local MCP port, add `-ModelContextProtocolPort=8027` for this session.
4. Close the project before rebuilding. Run `scripts/build-mac.sh` after compiling the editor target. Open the new `Lot17.app` in the timestamped folder under `Packaged/Mac/`. Each run archives a fresh, locally signed Development build.

## What to edit

- In the World Outliner, **Start** holds the initial player position and **Cameras** holds Doorway and Listing. The **Shed** actors carry the sight-line tag. **Limits** contains the invisible boundaries. They stop walking without hiding the lake from line traces.
- In `Source/Lot17/RanchWalker.cpp`, adjust the camera offset, field of view and walk speed. The controls are in `Config/DefaultInput.ini`. The game mode and startup map are in `Config/DefaultEngine.ini`.
- In `Content/Lot17/Materials`, edit the Color and Roughness parameters on the material instances. Vegetation uses vertex colors. The custom scenery meshes and stock Unreal shapes need no external packs.
- The engine's bundled Procedural Mesh Component plugin draws the loader and the changing ground. The original equipment geometry, engine sound and granular sand pattern use no downloaded packs. Edit the sand material in `Content/Lot17/Materials/M_Fill`. See [loader tuning](M1.md) for controls and simulation settings.

## Verify

`scripts/accept.sh` checks the Git index, text settings, milestone structure, links and storage pointers without Unreal. Stage any new assets first. Run `scripts/test-soil.sh`, `scripts/test-lanai.sh`, `scripts/test-flip.sh` and `scripts/test-cottage.sh` with a C++20 compiler. Run the [walk](M0.md), [loader](M1.md), [demolition](M2.md), [lanai](M3.md), [sale](M4.md) and [cottage](M5.md) tests separately for gameplay, pictures and timing.

## Assets and collaboration

Lock the map you intend to edit. Use `git lfs lock Content/Lot17/Maps/LakeviewRanch.umap` before changing the shared map and `git lfs unlock Content/Lot17/Maps/LakeviewRanch.umap` after integration. The three PNGs in [concept](concept/) are visual studies. They differ slightly in layout. Use the in-game cameras for comparable views.

Keith supplied the [Lot 17 design kit](DESIGN.md) v1 on December 27, 2026. The masters live in `Art/Brand`. Keep the two OFL notices with the five fonts. Keep store and social artwork private. The repository contains the imports and requires no regeneration for play. After editing the kit, [refresh the imports](M3.md#design-kit) on Studio.

Cypress Point reuses the ranch scenery and design kit. The second map, low-tint glass and cottage meshes are original. [Map creation](../scripts/create-cypress.py) and [glass creation](../scripts/create-glass.py) are one-time Unreal Python scripts. Each refuses to overwrite the tracked asset. Both maps cook through `Config/DefaultGame.ini`.

[M6 surface sources and authoring](M6.md#materials-and-scenery) lists the CC0 sources, the imported texture set and how to rebuild the scenery. The levels and materials are checked in. Before changing scenery lock both maps and any affected shared assets.

Record any future packs here with their source, version, permitted use, install location and fallback. Local Fab downloads stay under the ignored `Content/Fab/` directory. The clean build must run without untracked packs.
