import os
import unreal

PROJECT = r"C:\Users\Brandon\Desktop\Hold the Line"
UNIT_DIR = os.path.join(PROJECT, "SourceArt", "Units")
BUILDING_DIR = os.path.join(PROJECT, "SourceArt", "Buildings")
MANIFEST = os.path.join(PROJECT, "SourceArt", "import_manifest.txt")

UNITS = [
    ("continental_regular.fbx", "/Game/HoldTheLine/Units/ContinentalRegular", "SK_ContinentalRegular"),
    ("british_line_infantry.fbx", "/Game/HoldTheLine/Units/BritishLineInfantry", "SK_BritishLineInfantry"),
    ("continental_militiaman.fbx", "/Game/HoldTheLine/Units/ContinentalMilitiaman", "SK_ContinentalMilitiaman"),
    ("british_camp_follower.fbx", "/Game/HoldTheLine/Units/BritishCampFollower", "SK_BritishCampFollower"),
]

BUILDINGS = [
    ("continental_headquarters.glb", "/Game/HoldTheLine/Buildings/ContinentalHeadquarters", "SM_ContinentalHeadquarters"),
    ("british_headquarters.glb", "/Game/HoldTheLine/Buildings/BritishHeadquarters", "SM_BritishHeadquarters"),
    ("farm.glb", "/Game/HoldTheLine/Buildings/Farm", "SM_Farm"),
    ("lumber_camp.glb", "/Game/HoldTheLine/Buildings/LumberCamp", "SM_LumberCamp"),
    ("powder_mill.glb", "/Game/HoldTheLine/Buildings/PowderMill", "SM_PowderMill"),
    ("barracks.glb", "/Game/HoldTheLine/Buildings/Barracks", "SM_Barracks"),
    ("artillery_park.glb", "/Game/HoldTheLine/Buildings/ArtilleryPark", "SM_ArtilleryPark"),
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
asset_lib = unreal.EditorAssetLibrary

# Remove the first shared-folder import so materials cannot collide.
if asset_lib.does_directory_exist("/Game/HoldTheLine/Units"):
    for path in asset_lib.list_assets("/Game/HoldTheLine/Units", recursive=False, include_folder=False):
        asset_lib.delete_asset(path)

for filename, dest_path, dest_name in UNITS:
    src = os.path.join(UNIT_DIR, filename)
    if not os.path.isfile(src):
        lines.append("MISSING " + src)
        continue
    paths = import_fbx(src, dest_path, dest_name)
    found = find_asset(dest_path, dest_name, "SkeletalMesh")
    lines.append("UNIT {} => {} | mesh {}".format(filename, paths, found))
    if found:
        mesh = asset_lib.load_asset(found)
        bounds = mesh.get_bounds()
        lines.append("BOUNDS {} origin={} extent={}".format(dest_name, bounds.origin, bounds.box_extent))

for filename, dest_path, dest_name in BUILDINGS:
    src = os.path.join(BUILDING_DIR, filename)
    if not os.path.isfile(src):
        lines.append("MISSING " + src)
        continue
    paths = import_glb(src, dest_path, dest_name)
    found = find_asset(dest_path, dest_name, "StaticMesh")
    lines.append("BUILDING {} => {} | mesh {}".format(filename, paths, found))
    if found:
        mesh = asset_lib.load_asset(found)
        bounds = mesh.get_bounds()
        lines.append("BOUNDS {} origin={} extent={}".format(dest_name, bounds.origin, bounds.box_extent))

asset_lib.save_directory("/Game/HoldTheLine")
with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line asset import complete")
