#!/usr/bin/env bash
# Fast checks for a clean checkout, independent of Unreal and downloaded content.
set -eu
cd "$(dirname "$0")/.."
bash -n scripts/build-mac.sh
bash -n scripts/editor-mac.sh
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
check(any(module["Name"] == "Lot17" and module["Type"] == "Runtime"
          for module in project.get("Modules", [])), "Missing Lot17 runtime module")
settings = configparser.ConfigParser()
settings.read("Config/DefaultEngine.ini")
# Unreal repeats +MapsToCook for each map. Check this array separately.
game = Path("Config/DefaultGame.ini").read_text().splitlines()
settings.read_string("\n".join(line for line in game if not line.startswith("+MapsToCook=")))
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
# These files are used by the runtime font, HUD and app bundle. Check names
# against the index so a locally imported texture cannot mask a missing asset.
kit = Path("Art/Brand")
catalog = Path("Build/Mac/Resources/Assets.xcassets/AppIcon.appiconset")
for image in json.loads((catalog / "Contents.json").read_text())["images"]:
    check(str(catalog / image["filename"]) in tracked, "Missing Mac icon")
for font in re.findall(r'TEXT\("([^"]+\.ttf)"\)', Path("Source/Lot17/RanchHUD.cpp").read_text()):
    check(str(kit / "fonts" / font) in tracked, f"Missing font: {font}")
for texture in [*kit.glob("ui/*/png/T_*.png"), *kit.glob("in-world/png/T_*.png")]:
    group = "Signs" if "in-world" in texture.parts else "UI"
    imported = f"Content/Lot17/{group}/{texture.stem}.uasset"
    check(imported in tracked, f"Import {texture} with scripts/import-brand.py")
for material in ["M_ForSale", "M_Sold"]:
    check(f"Content/Lot17/Signs/{material}.uasset" in tracked, f"Missing sign material: {material}")
check("Content/Splash/Splash.png" in tracked, "Missing splash")
maps = settings["/Script/EngineSettings.GameMapsSettings"]
for key in ("EditorStartupMap", "GameDefaultMap"):
    check(maps[key] == "/Game/Lot17/Maps/LakeviewRanch.LakeviewRanch",
          f"{key} must open Lakeview Ranch")
surfaces = Path("Content/Lot17/Surfaces")
source = Path("scripts/author-surfaces.py").read_text()
for script in ("author-surfaces", "dress-lots"):
    path = Path(f"scripts/{script}.py")
    compile(path.read_text(), str(path), "exec")
for name in [*re.findall(r'^material\("(M_\w+)"', source, re.M),
             "SM_Limbs", "SM_Canopy", "SM_Fans", "SM_Windbreak"]:
    check(str(surfaces / (name+".uasset")) in tracked, f"Missing surface asset: {name}")
for texture in ("brushed_concrete", "grass_ground", "grass_path_3", "grey_roof_01", "oak_wood_planks",
                "plywood", "twigs_alpha", "twigs_diff"):
    for suffix in ([""] if texture.startswith(("twigs","plywood")) else ["", "_N"]):
        check(str(surfaces / f"T_{texture}{suffix}.uasset") in tracked, f"Missing scan: {texture}{suffix}")
check("Content/Lot17/Materials/M_CottageGlass.uasset" in tracked, "Missing cottage glazing")
for name in ("LakeviewRanch", "CypressPoint"):
    check(f"Content/Lot17/Maps/{name}.umap" in tracked, f"Missing level: {name}")
    check(f'+MapsToCook=(FilePath="/Game/Lot17/Maps/{name}")' in game,
          f"Missing packaged level: {name}")
check(maps["GlobalDefaultGameMode"] == "/Script/Lot17.RanchGameMode", "Wrong game mode")
for name in filter(None, tracked):
    path = Path(name)
    check(not name.startswith("Content/Fab/"), f"Local pack staged: {name}")
    if path.suffix.lower() in (".umap", ".uasset", ".ubulk") or name=="Content/Splash/Splash.png":
        blob = subprocess.check_output(["git", "show", ":" + name])
        check(re.fullmatch(rb"version https://git-lfs.github.com/spec/v1\noid sha256:[0-9a-f]{64}\nsize [1-9][0-9]*\n", blob),
              f"Expected Git LFS pointer in index: {name}")
    if path.suffix == ".md":
        for ref in re.findall(r"\]\(([^)]+)\)", path.read_text()):
            if ref.startswith(("https://", "http://", "#")):
                continue
            target = path.parent / ref.split("#")[0]
            check(target.exists(), f"Broken link in {name}: {ref}")
print("Repository checks passed. Unreal runtime tests are separate.")
PY
