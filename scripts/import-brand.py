"""Run via the Unreal Python commandlet when the supplied kit changes."""
from pathlib import Path
import unreal as ue

root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "Art/Brand"
tools = ue.AssetToolsHelpers.get_asset_tools()
library = ue.EditorAssetLibrary
tasks = []
for folder in ("ui/icons/png", "ui/hud/png", "in-world/png"):
    for src in sorted((root / folder).glob("T_*.png")):
        task = ue.AssetImportTask()
        task.filename = str(src)
        task.destination_path = "/Game/Lot17/" + ("UI" if folder.startswith("ui") else "Signs")
        task.automated = True
        task.replace_existing = True
        tasks.append(task)
assert len(tasks) == 44
tools.import_asset_tasks(tasks)
for task in tasks:
    paths = task.imported_object_paths
    assert len(paths) == 1, task.filename
    asset = library.load_asset(paths[0])
    if "/UI/" in paths[0]:
        asset.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_EDITOR_ICON)
        asset.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_UI)
        asset.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    asset.set_editor_property("srgb", True)
    assert library.save_loaded_asset(asset, False)

mat = library.load_asset("/Game/Lot17/Signs/M_Stake") if library.does_asset_exist("/Game/Lot17/Signs/M_Stake") else tools.create_asset(
    "M_Stake", "/Game/Lot17/Signs", ue.Material, ue.MaterialFactoryNew())
edit = ue.MaterialEditingLibrary
edit.delete_all_material_expressions(mat)
sample = edit.create_material_expression(mat, ue.MaterialExpressionTextureSample, -400, 0)
sample.set_editor_property("texture", library.load_asset("/Game/Lot17/Signs/T_Stake_Lot17"))
assert edit.connect_material_property(sample, "RGB", ue.MaterialProperty.MP_BASE_COLOR)
mat.set_editor_property("two_sided", True)
assert library.save_loaded_asset(mat, False)
ue.log("Brand ready")
