"""Create the low-tint cottage glazing once. Reuse the asset in the editor."""
import unreal as ue

folder = "/Game/Lot17/Materials"
assert not ue.EditorAssetLibrary.does_asset_exist(folder + "/M_CottageGlass")
mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
    "M_CottageGlass", folder, ue.Material, ue.MaterialFactoryNew())
mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("translucency_lighting_mode", ue.TranslucencyLightingMode.TLM_SURFACE)
edit = ue.MaterialEditingLibrary
color = edit.create_material_expression(mat, ue.MaterialExpressionConstant3Vector, -300, 0)
color.set_editor_property("constant", ue.LinearColor(.16, .37, .4, 1))
assert edit.connect_material_property(color, "", ue.MaterialProperty.MP_BASE_COLOR)
opacity = edit.create_material_expression(mat, ue.MaterialExpressionConstant, -300, 180)
opacity.set_editor_property("r", .14)
assert edit.connect_material_property(opacity, "", ue.MaterialProperty.MP_OPACITY)
assert ue.EditorAssetLibrary.save_loaded_asset(mat, False)
ue.log("Glass saved")
