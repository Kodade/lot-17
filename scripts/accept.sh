#!/usr/bin/env bash
# Fast checks for a clean checkout, independent of Unreal and downloaded content.
set -eu
cd "$(dirname "$0")/.."
bash -n scripts/build-mac.sh
python3 - <<'PY'
import configparser
import json
import re
import subprocess
from pathlib import Path

def check(ok, message):
    if not ok:
        raise SystemExit(message)

project = json.loads(Path("Lot17.uproject").read_text())
check(project["FileVersion"] == 3 and project["EngineAssociation"] == "5.9",
      "Expected an Unreal 5.9 project")
settings = configparser.ConfigParser()
settings.read(["Config/DefaultEngine.ini", "Config/DefaultGame.ini"])
check(settings["/Script/EngineSettings.GeneralProjectSettings"]["ProjectName"] == "Lot 17",
      "Game name missing or incorrect")
renderer = settings["/Script/Engine.RendererSettings"]
check(renderer.getboolean("r.GenerateMeshDistanceFields") and
      renderer.getint("r.DynamicGlobalIlluminationMethod") == 1,
      "Check software Lumen settings")
check(Path("CLAUDE.md").read_text() == "@AGENTS.md\n", "Unexpected CLAUDE.md")
plan = Path("docs/PLAN.md").read_text()
steps = re.findall(r"^\| (M\d+) \| ([^|]+) \| ([^|]+) \|", plan, re.M)
seen = set()
for i, (step, title, deps) in enumerate(steps):
    check(step == f"M{i}" and f"### {step} — {title}" in plan, f"Missing or out of order: {step}")
    check(deps == "—" or set(deps.split(", ")) <= seen, f"Invalid dependencies for {step}")
    seen.add(step)
check(len(steps) >= 7, "Missing milestones")
tracked = subprocess.check_output(["git","ls-files","-z"]).decode().split("\0")
for name in filter(None, tracked):
    path = Path(name)
    check(not name.startswith("Content/Fab/"), f"Local pack staged: {name}")
    if path.suffix.lower() in (".umap", ".uasset", ".ubulk"):
        blob = subprocess.check_output(["git", "show", ":" + name])
        check(blob.startswith(b"version https://git-lfs.github.com/spec/v1\n"),
              f"Expected Git LFS pointer in index: {name}")
    if path.suffix == ".md":
        for ref in re.findall(r"\]\(([^)]+)\)", path.read_text()):
            if ref.startswith(("https://", "http://", "#")):
                continue
            target = path.parent / ref.split("#")[0]
            check(target.exists(), f"Broken link in {name}: {ref}")
print("Repository checks passed. Unreal runtime tests are separate.")
PY
