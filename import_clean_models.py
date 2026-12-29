
import os, unreal

CLEAN = "/Users/baileyjones/Documents/Unreal Projects/GTA7/RawAssets/clean_models"
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
editor_asset_lib = unreal.EditorAssetLibrary

# Configure Interchange static mesh pipeline to combine meshes into 1 clean StaticMesh per car/tree
for fn in sorted(os.listdir(CLEAN)):
    if fn.lower().endswith(".glb"):
        slug = os.path.splitext(fn)[0].replace("-", "_")
        dest = f"/Game/LittleMexico/CleanModels/{slug}"
        t = unreal.AssetImportTask()
        t.filename = os.path.join(CLEAN, fn)
        t.destination_path = dest
        t.automated = True
        t.replace_existing = True
        t.save = True
        asset_tools.import_asset_tasks([t])
        unreal.log(f"LM_CLEAN_IMPORT: {fn} -> {dest}")

editor_asset_lib.save_directory("/Game/LittleMexico/CleanModels", only_if_is_dirty=False, recursive=True)
unreal.log("LM_CLEAN_IMPORT_DONE")
