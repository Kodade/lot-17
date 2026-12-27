"""Create the two printed sign materials from the imported Lot 17 kit."""
import unreal as ue

folder = "/Game/Lot17/Signs"
edit = ue.MaterialEditingLibrary
library = ue.EditorAssetLibrary
for side in ("ForSale", "Sold"):
    name = "M_" + side
    mat = (library.load_asset(folder + "/" + name) if library.does_asset_exist(folder + "/" + name)
           else ue.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, ue.Material, ue.MaterialFactoryNew()))
    edit.delete_all_material_expressions(mat)
    sample = edit.create_material_expression(mat, ue.MaterialExpressionTextureSample, -400, 0)
    sample.set_editor_property("texture", library.load_asset(folder + "/T_Sign_" + side))
    assert edit.connect_material_property(sample, "RGB", ue.MaterialProperty.MP_BASE_COLOR)
    mat.set_editor_property("two_sided", True)
    assert library.save_loaded_asset(mat, False)
ue.log("Sign materials saved")
