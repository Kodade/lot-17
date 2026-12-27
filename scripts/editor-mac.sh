#!/usr/bin/env bash
# Build the native game module before opening a fresh project.
set -eu
cd "$(dirname "$0")/.."
engine=${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}
build="$engine/Engine/Build/BatchFiles/Mac/Build.sh"
editor="$engine/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
if [ "$(uname -s)" != Darwin ] || [ ! -x "$build" ] || [ ! -x "$editor" ]; then
  echo "Use Studio with UE_ROOT pointing to Unreal 5.9. See docs/SETUP.md." >&2
  exit 1
fi
"$build" Lot17Editor Mac Development -Project="$PWD/Lot17.uproject" -NoHotReloadFromIDE -MaxParallelActions=5
exec "$editor" "$PWD/Lot17.uproject" "$@"
