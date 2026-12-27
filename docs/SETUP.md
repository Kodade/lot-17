# Working on Studio

## Walk the lot

Use **WASD** to walk and the **mouse** to look around. The game starts just inside the sliding door. Walk out onto the path. Turn left before the shed, pass under the oak and walk out toward the lake. Turn around to see the house from the listing side. Quit the Mac app with **⌘Q**. In the editor, press **Esc** to end play.

This is a scale study. The shed is solid, the equipment comes next and demolition follows that. The house interior and exterior finishes are placeholders.

## First launch from source

1. From the project root, run `git lfs install --local` and `git lfs pull`. A clean Git checkout with only pointers cannot load the map. Verify with `git lfs fsck`.
2. Install Unreal Engine 5.9 and a compatible Xcode with the Metal toolchain. Check `xcodebuild -version`, `xcode-select -p` and `xcrun -find metal`. Compare against [Epic's Mac requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine). Set `UE_ROOT` if the editor lives outside `/Users/Shared/Epic Games/UE_5.9`.
3. Run `scripts/editor-mac.sh` to compile the game module and open the level. Press Play. Use `scripts/editor-mac.sh -game` for a standalone game window. If a second Unreal project already uses the editor's local MCP port, add `-ModelContextProtocolPort=8027` for this session.
4. Close the project before rebuilding. Run `scripts/build-mac.sh` after compiling the editor target. Open the new `Lot17.app` in the timestamped folder under `Packaged/Mac/`. Each run archives a fresh, locally signed Development build.

## What to edit

- In the World Outliner, **Start** holds the initial player position and **Cameras** holds Doorway and Listing. The **Shed** actors carry the sight-line tag. **Limits** contains the invisible boundaries. They stop walking without hiding the lake from line traces.
- In `Source/Lot17/RanchWalker.cpp`, adjust the camera offset, field of view and walk speed. The controls are in `Config/DefaultInput.ini`. The game mode and startup map are in `Config/DefaultEngine.ini`.
- In `Content/Lot17/Materials`, edit the Color and Roughness parameters on the material instances. Vegetation uses vertex colors. The custom scenery meshes and stock Unreal shapes need no external packs.

## Verify

`scripts/accept.sh` checks the Git index, text settings, milestone structure, links and storage pointers without Unreal. Stage any new assets first. Run the [walk test](M0.md) separately for actual gameplay, pictures and timing.

## Assets and collaboration

Use `git lfs lock Content/Lot17/Maps/LakeviewRanch.umap` before changing the shared map and `git lfs unlock Content/Lot17/Maps/LakeviewRanch.umap` after integration. The three PNGs in [concept](concept/) are visual studies. They differ slightly in layout. Use the in-game cameras for comparable views.

Record any future packs here with their source, version, permitted use, install location and fallback. Local Fab downloads stay under the ignored `Content/Fab/` directory. The clean build must run without untracked packs.
