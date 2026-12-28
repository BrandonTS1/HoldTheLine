import os
import unreal

SRC = r"C:\Users\Brandon\Desktop\Hold the Line\customassets\Village.glb"
DEST_PATH = "/Game/HoldTheLine/Towns/Village"
DEST_NAME = "SM_Village"
MANIFEST = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\village_import_manifest.txt"

lines = []
if not os.path.isfile(SRC):
    lines.append("MISSING " + SRC)
else:
    task = unreal.AssetImportTask()
    task.filename = SRC
    task.destination_path = DEST_PATH
    task.destination_name = DEST_NAME
    task.replace_existing = True
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    paths = [str(p) for p in task.imported_object_paths]
    lines.append("IMPORT " + str(paths))

    asset_lib = unreal.EditorAssetLibrary
    preferred = "{}/{}.{}".format(DEST_PATH, DEST_NAME, DEST_NAME)
    found = preferred if asset_lib.does_asset_exist(preferred) else ""
    if not found:
        for path in asset_lib.list_assets(DEST_PATH, recursive=True, include_folder=False):
            loaded = asset_lib.load_asset(path)
            if loaded and loaded.get_class().get_name() == "StaticMesh":
                found = path
                break
    lines.append("MESH " + found)
    if found:
        mesh = asset_lib.load_asset(found)
        bounds = mesh.get_bounds()
        lines.append("BOUNDS origin={} extent={}".format(bounds.origin, bounds.box_extent))
        try:
            nanite = mesh.get_editor_property("nanite_settings")
            lines.append("NANITE enabled={}".format(nanite.enabled))
        except Exception as exc:
            lines.append("NANITE error {}".format(exc))
        mats = mesh.static_materials
        lines.append("MATERIALS {}".format(len(mats)))
        for i, slot in enumerate(mats):
            mat = slot.material_interface
            lines.append("MAT {} {}".format(i, mat.get_path_name() if mat else "none"))

asset_lib = unreal.EditorAssetLibrary
if asset_lib.does_directory_exist(DEST_PATH):
    asset_lib.save_directory(DEST_PATH)

with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Village import complete")
for line in lines:
    unreal.log(line)
