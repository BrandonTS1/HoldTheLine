import os
import unreal

UNIT_DIR = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units"
MANIFEST = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\unit_import_manifest.txt"

UNITS = [
    ("continental_regular.fbx", "/Game/HoldTheLine/Units", "SK_ContinentalRegular"),
    ("british_line_infantry.fbx", "/Game/HoldTheLine/Units", "SK_BritishLineInfantry"),
    ("continental_militiaman.fbx", "/Game/HoldTheLine/Units", "SK_ContinentalMilitiaman"),
    ("british_camp_follower.fbx", "/Game/HoldTheLine/Units", "SK_BritishCampFollower"),
]


def import_fbx(src, dest_path, dest_name):
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_path
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True

    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_as_skeletal = True
    options.import_animations = False
    options.import_materials = True
    options.import_textures = True
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
    options.skeletal_mesh_import_data.set_editor_property("import_morph_targets", False)
    options.skeletal_mesh_import_data.set_editor_property("convert_scene", True)
    options.skeletal_mesh_import_data.set_editor_property("import_meshes_in_bone_hierarchy", True)
    task.options = options

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.imported_object_paths]


lines = []
asset_lib = unreal.EditorAssetLibrary
for filename, dest_path, dest_name in UNITS:
    src = os.path.join(UNIT_DIR, filename)
    if not os.path.isfile(src):
        lines.append("MISSING " + src)
        continue
    paths = import_fbx(src, dest_path, dest_name)
    lines.append("{} => {}".format(filename, paths))

rename_map = {
    "/Game/HoldTheLine/Units/continental_regular": "/Game/HoldTheLine/Units/SK_ContinentalRegular",
    "/Game/HoldTheLine/Units/british_line_infantry": "/Game/HoldTheLine/Units/SK_BritishLineInfantry",
    "/Game/HoldTheLine/Units/continental_militiaman": "/Game/HoldTheLine/Units/SK_ContinentalMilitiaman",
    "/Game/HoldTheLine/Units/british_camp_follower": "/Game/HoldTheLine/Units/SK_BritishCampFollower",
}
for src_path, dst_path in rename_map.items():
    if asset_lib.does_asset_exist(src_path) and not asset_lib.does_asset_exist(dst_path):
        asset_lib.rename_asset(src_path, dst_path)
        lines.append("RENAMED {} -> {}".format(src_path, dst_path))

# Record bounds for scale checks.
for dest_name in [
    "SK_ContinentalRegular",
    "SK_BritishLineInfantry",
    "SK_ContinentalMilitiaman",
    "SK_BritishCampFollower",
]:
    path = "/Game/HoldTheLine/Units/{}.{}".format(dest_name, dest_name)
    if asset_lib.does_asset_exist(path):
        mesh = asset_lib.load_asset(path)
        bounds = mesh.get_bounds()
        lines.append("BOUNDS {} origin={} extent={}".format(dest_name, bounds.origin, bounds.box_extent))
    else:
        lines.append("MISSING ASSET " + path)

asset_lib.save_directory("/Game/HoldTheLine/Units")
with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line unit import complete")
