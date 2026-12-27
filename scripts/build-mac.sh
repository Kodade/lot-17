#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
engine=${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}
uat="$engine/Engine/Build/BatchFiles/RunUAT.sh"
if [ "$(uname -s)" != Darwin ] || [ ! -x "$uat" ]; then
  echo "Use Studio with UE_ROOT pointing to Unreal 5.9. See docs/SETUP.md." >&2
  exit 1
fi
map=Content/Lot17/Maps/LakeviewRanch.umap
if [ ! -s "$map" ] || [ "$(wc -c < "$map")" -lt 256 ]; then
  echo "Missing LakeviewRanch map. Run git lfs pull first." >&2
  exit 1
fi
# Archive to a fresh directory so old signed bundles are never overlaid.
out="$PWD/Packaged/Mac/$(date +%Y%m%d-%H%M%S)"
mkdir -p "$out"
echo "Archiving to $out"
"$uat" BuildCookRun -project="$PWD/Lot17.uproject" -platform=Mac \
  -clientconfig=Development -build -cook -stage -pak -iostore -package -archive \
  -archivedirectory="$out" -nop4 -utf8output -unattended

# Startup needs the splash as a loose file before the pak mounts.
app="$out/Lot17.app"
if [ ! -d "$app" ]; then app="$out/Mac/Lot17.app"; fi
cmp Content/Splash/Splash.png "$app/Contents/UE/Lot17/Content/Splash/Splash.png"
codesign --verify --deep --strict "$app"
