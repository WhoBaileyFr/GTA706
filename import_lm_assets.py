
import os, unreal

ROOT = "/Users/baileyjones/Documents/Unreal Projects/GTA7/RawAssets"
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
editor_asset_lib = unreal.EditorAssetLibrary

# 1. Import high-poly GLB cars & trees FIRST and save each immediately!
mod_dir = os.path.join(ROOT, "models")
for fn in sorted(os.listdir(mod_dir)):
    if fn.lower().endswith(".glb"):
        slug = os.path.splitext(fn)[0].replace("-", "_")
        dest = f"/Game/LittleMexico/Models/{slug}"
        t = unreal.AssetImportTask()
        t.filename = os.path.join(mod_dir, fn)
        t.destination_path = dest
        t.automated = True
        t.replace_existing = True
        t.save = True
        asset_tools.import_asset_tasks([t])
        unreal.log(f"LM_IMPORT: Imported GLB {fn} -> {dest}")

editor_asset_lib.save_directory("/Game/LittleMexico/Models", only_if_is_dirty=False, recursive=True)

# 2. Build clean UE5 PBR Materials using already-imported photographic diffuse textures (no sRGB mutation!)
mel = unreal.MaterialEditingLibrary
mat_factory = unreal.MaterialFactoryNew()

def make_mat(mat_name, diff_name, tile_u=4.0, tile_v=4.0, roughness=0.65):
    pkg_path = "/Game/LittleMexico/Materials"
    full_path = f"{pkg_path}/{mat_name}"
    if editor_asset_lib.does_asset_exist(full_path):
        editor_asset_lib.delete_asset(full_path)
    mat = asset_tools.create_asset(mat_name, pkg_path, unreal.Material, mat_factory)
    if not mat:
        return
    tc = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -600, 0)
    tc.u_tiling = tile_u
    tc.v_tiling = tile_v

    tpath = f"/Game/LittleMexico/Textures/{diff_name}.{diff_name}"
    tex = unreal.load_asset(tpath)
    if tex:
        samp = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -300, -150)
        samp.texture = tex
        mel.connect_material_expressions(tc, "", samp, "UVs")
        mel.connect_material_property(samp, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    rc = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 120)
    rc.r = roughness
    mel.connect_material_property(rc, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.recompile_material(mat)
    editor_asset_lib.save_loaded_asset(mat)
    unreal.log("LM_IMPORT: Built Material " + full_path)

make_mat("M_LM_Asphalt",  "asphalt_diff",  18.0, 2.5, 0.38)
make_mat("M_LM_Concrete", "concrete_diff", 12.0, 2.0, 0.78)
make_mat("M_LM_Brick",    "brick_diff",     4.0, 3.0, 0.82)
make_mat("M_LM_Plaster",  "plaster_diff",   3.0, 2.0, 0.76)
make_mat("M_LM_Granite",  "granite_diff",   6.0, 6.0, 0.55)
make_mat("M_LM_Rock",     "rock_diff",      8.0, 4.0, 0.88)

editor_asset_lib.save_directory("/Game/LittleMexico", only_if_is_dirty=False, recursive=True)
unreal.log("LM_IMPORT_ALL_DONE")
