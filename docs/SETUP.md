# Working on Studio

The repository checks need Git, Bash and Python 3. Run `scripts/accept.sh` from the root. They validate text settings, milestone structure, references and Git LFS storage. A passing check makes no claim about gameplay.

## M0 • First launch

1. Use a local clone on Studio with [Git LFS](https://git-lfs.com/) available. Run `git lfs install --local` and `git lfs pull` before opening assets. The initial scaffold includes no Unreal binaries.
2. Use the Unreal 5.9 editor and a compatible Xcode installation. Compare the installed versions with [Epic's macOS requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine). Check `xcodebuild -version` and `xcode-select -p`. Record the exact versions. No third-party plugins are required.
3. Open `Lot17.uproject` from the editor. If the editor offers a version conversion, check the selected engine first. Create a basic level, save as `/Game/Lot17/Maps/LakeviewRanch` and set both editor and game startup maps in Project Settings → Maps & Modes. Add a walking pawn, player start and the sight line described in [the plan](PLAN.md).
4. Close and reopen the project. Play in editor, then run `scripts/build-mac.sh`. Set `UE_ROOT` to the installed engine directory if it differs from the default. Open the resulting local build under `Packaged/Mac/`. Verify the startup map, walk the site and record results separately for editor and packaged play.

## Assets and collaboration

- Git LFS stores large binary game assets separately from the text history. Use `git lfs lock Content/Lot17/Maps/LakeviewRanch.umap` before changing the shared map, then `git lfs unlock Content/Lot17/Maps/LakeviewRanch.umap` after integration.
- The three PNG files in [concept](concept/) are original visual studies stored as ordinary documentation. Their layouts differ slightly. Derive both listing views from one fixed camera in the actual game.
- No third-party asset packs are needed for the first blockout. Record source, version, permitted use, install location and fallback here before relying on a pack. Keep local Fab downloads in the ignored `Content/Fab/` directory. The clean build must run without untracked packs.
