import os
import unreal

RESOURCE_DIR = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Resources"
ANIM_DIR = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units\Anims"
MANIFEST = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\resource_import_manifest.txt"

RESOURCES = [
    ("tree_oak.glb", "/Game/HoldTheLine/Resources/Trees", "SM_TreeOak"),
    ("tree_default.glb", "/Game/HoldTheLine/Resources/Trees", "SM_TreeDefault"),
    ("tree_detailed.glb", "/Game/HoldTheLine/Resources/Trees", "SM_TreeDetailed"),
    ("tree_pineTallA.glb", "/Game/HoldTheLine/Resources/Trees", "SM_TreePine"),
    ("tree_fat.glb", "/Game/HoldTheLine/Resources/Trees", "SM_TreeFat"),
    ("Wheat_Crop.fbx", "/Game/HoldTheLine/Resources/Food", "SM_WheatCrop"),
    ("Corn_Crop.fbx", "/Game/HoldTheLine/Resources/Food", "SM_CornCrop"),
    ("barrel.glb", "/Game/HoldTheLine/Resources/Powder", "SM_PowderBarrel"),
    ("crate.glb", "/Game/HoldTheLine/Resources/Powder", "SM_PowderCrate"),
]

ANIMS = [
    ("continental_regular_walk.fbx", "/Game/HoldTheLine/Units/ContinentalRegular", "A_ContinentalRegular_Walk", "/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular_Skeleton.SK_ContinentalRegular_Skeleton"),
    ("british_line_infantry_walk.fbx", "/Game/HoldTheLine/Units/BritishLineInfantry", "A_BritishLineInfantry_Walk", "/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry_Skeleton.SK_BritishLineInfantry_Skeleton"),
    ("continental_militiaman_walk.fbx", "/Game/HoldTheLine/Units/ContinentalMilitiaman", "A_ContinentalMilitiaman_Walk", "/Game/HoldTheLine/Units/ContinentalMilitiaman/SK_ContinentalMilitiaman_Skeleton.SK_ContinentalMilitiaman_Skeleton"),
    ("british_camp_follower_walk.fbx", "/Game/HoldTheLine/Units/BritishCampFollower", "A_BritishCampFollower_Walk", "/Game/HoldTheLine/Units/BritishCampFollower/SK_BritishCampFollower_Skeleton.SK_BritishCampFollower_Skeleton"),
]


def import_static_glb(src, dest_path, dest_name):
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_path
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.imported_object_paths]


def import_static_fbx(src, dest_path, dest_name):
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_path
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True

    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_as_skeletal = False
    options.import_animations = False
    options.import_materials = True
    options.import_textures = True
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    options.static_mesh_import_data.set_editor_property("convert_scene", True)
    options.static_mesh_import_data.set_editor_property("combine_meshes", True)
    options.static_mesh_import_data.set_editor_property("auto_generate_collision", True)
    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.imported_object_paths]


def import_walk_anim(src, dest_path, dest_name, skeleton_path):
    skeleton = unreal.EditorAssetLibrary.load_asset(skeleton_path)
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_path
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True

    options = unreal.FbxImportUI()
    options.import_mesh = False
    options.import_as_skeletal = True
    options.import_animations = True
    options.import_materials = False
    options.import_textures = False
    options.skeleton = skeleton
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
    options.anim_sequence_import_data.set_editor_property("convert_scene", True)
    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.imported_object_paths]


def find_asset(dest_path, class_name, preferred_name):
    asset_lib = unreal.EditorAssetLibrary
    preferred = "{}/{}.{}".format(dest_path, preferred_name, preferred_name)
    if asset_lib.does_asset_exist(preferred):
        return preferred
    for path in asset_lib.list_assets(dest_path, recursive=True, include_folder=False):
        loaded = asset_lib.load_asset(path)
        if loaded and loaded.get_class().get_name() == class_name and preferred_name.lower() in path.lower():
            return path
    for path in asset_lib.list_assets(dest_path, recursive=False, include_folder=False):
        loaded = asset_lib.load_asset(path)
        if loaded and loaded.get_class().get_name() == class_name:
            return path
    return ""


lines = []
asset_lib = unreal.EditorAssetLibrary

for filename, dest_path, dest_name in RESOURCES:
    src = os.path.join(RESOURCE_DIR, filename)
    if not os.path.isfile(src):
        lines.append("MISSING " + src)
        continue
    if filename.lower().endswith(".fbx"):
        paths = import_static_fbx(src, dest_path, dest_name)
    else:
        paths = import_static_glb(src, dest_path, dest_name)
    found = find_asset(dest_path, "StaticMesh", dest_name)
    if found and found != "{}/{}.{}".format(dest_path, dest_name, dest_name):
        target = "{}/{}".format(dest_path, dest_name)
        if not asset_lib.does_asset_exist(target):
            asset_lib.rename_asset(found.split(".")[0], target)
            found = target + "." + dest_name
    lines.append("RESOURCE {} => {} | {}".format(filename, paths, found))
    if found and asset_lib.does_asset_exist(found):
        mesh = asset_lib.load_asset(found)
        bounds = mesh.get_bounds()
        lines.append("BOUNDS {} origin={} extent={}".format(dest_name, bounds.origin, bounds.box_extent))

for filename, dest_path, dest_name, skeleton_path in ANIMS:
    src = os.path.join(ANIM_DIR, filename)
    if not os.path.isfile(src):
        lines.append("MISSING " + src)
        continue
    paths = import_walk_anim(src, dest_path, dest_name, skeleton_path)
    found = find_asset(dest_path, "AnimSequence", dest_name)
    if found and dest_name not in found:
        target = "{}/{}".format(dest_path, dest_name)
        if not asset_lib.does_asset_exist(target):
            asset_lib.rename_asset(found.split(".")[0], target)
            found = target + "." + dest_name
    lines.append("ANIM {} => {} | {}".format(filename, paths, found))

asset_lib.save_directory("/Game/HoldTheLine")
with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line resource and animation import complete")
