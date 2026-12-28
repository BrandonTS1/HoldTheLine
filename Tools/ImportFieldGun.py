import os
import unreal

PROJECT = r"C:\Users\Brandon\Desktop\Hold the Line"
SRC = os.path.join(PROJECT, "SourceArt", "Units", "field_gun.glb")
DEST_PATH = "/Game/HoldTheLine/Units/FieldGun"
DEST_NAME = "SM_FieldGun"
MANIFEST = os.path.join(PROJECT, "SourceArt", "field_gun_import_manifest.txt")


def import_glb(src, dest_path, dest_name):
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_path
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.imported_object_paths]


def find_asset(dest_path, dest_name, class_name):
    asset_lib = unreal.EditorAssetLibrary
    preferred = "{}/{}.{}".format(dest_path, dest_name, dest_name)
    if asset_lib.does_asset_exist(preferred):
        return preferred
    assets = asset_lib.list_assets(dest_path, recursive=True, include_folder=False)
    for path in assets:
        loaded = asset_lib.load_asset(path)
        if loaded and loaded.get_class().get_name() == class_name:
            return path
    return ""


lines = []
if not os.path.exists(SRC):
    lines.append("MISSING {}".format(SRC))
else:
    imported = import_glb(SRC, DEST_PATH, DEST_NAME)
    found = find_asset(DEST_PATH, DEST_NAME, "StaticMesh")
    lines.append("IMPORTED {} -> {}".format(SRC, imported))
    lines.append("FOUND {}".format(found))
    if found:
        mesh = unreal.EditorAssetLibrary.load_asset(found)
        if mesh:
            bounds = mesh.get_bounds()
            lines.append("BOUNDS origin={} extent={}".format(bounds.origin, bounds.box_extent))

with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
