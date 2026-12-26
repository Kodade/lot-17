#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
engine=${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}
uat="$engine/Engine/Build/BatchFiles/RunUAT.sh"
if [ "$(uname -s)" != Darwin ] || [ ! -x "$uat" ]; then
  echo "Use Studio with UE_ROOT pointing to Unreal 5.9. See docs/SETUP.md." >&2
  exit 1
fi
if [ ! -s Content/Lot17/Maps/LakeviewRanch.umap ]; then
  echo "Create the LakeviewRanch map in M0 before packaging." >&2
  exit 1
fi
exec "$uat" BuildCookRun -project="$PWD/Lot17.uproject" -platform=Mac \
  -clientconfig=Development -build -cook -stage -pak -archive \
  -archivedirectory="$PWD/Packaged/Mac" -unattended
