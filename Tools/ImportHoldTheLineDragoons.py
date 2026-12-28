import os
import unreal

UNIT_DIR = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units"
ANIM_DIR = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units\Anims"
MANIFEST = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\dragoon_import_manifest.txt"

UNITS = [
    ("cavalry_horse.fbx", "/Game/HoldTheLine/Units/CavalryHorse", "SK_CavalryHorse"),
    ("continental_light_dragoon.fbx", "/Game/HoldTheLine/Units/ContinentalLightDragoon", "SK_ContinentalLightDragoon"),
    ("british_dragoon.fbx", "/Game/HoldTheLine/Units/BritishDragoon", "SK_BritishDragoon"),
]

ANIMS = [
    ("cavalry_horse_idle.fbx", "/Game/HoldTheLine/Units/CavalryHorse", "A_CavalryHorse_Idle", "/Game/HoldTheLine/Units/CavalryHorse/SK_CavalryHorse_Skeleton.SK_CavalryHorse_Skeleton"),
    ("cavalry_horse_walk.fbx", "/Game/HoldTheLine/Units/CavalryHorse", "A_CavalryHorse_Walk", "/Game/HoldTheLine/Units/CavalryHorse/SK_CavalryHorse_Skeleton.SK_CavalryHorse_Skeleton"),
    ("cavalry_horse_canter.fbx", "/Game/HoldTheLine/Units/CavalryHorse", "A_CavalryHorse_Canter", "/Game/HoldTheLine/Units/CavalryHorse/SK_CavalryHorse_Skeleton.SK_CavalryHorse_Skeleton"),
    ("continental_light_dragoon_idle.fbx", "/Game/HoldTheLine/Units/ContinentalLightDragoon", "A_ContinentalLightDragoon_Idle", "/Game/HoldTheLine/Units/ContinentalLightDragoon/SK_ContinentalLightDragoon_Skeleton.SK_ContinentalLightDragoon_Skeleton"),
    ("continental_light_dragoon_sit.fbx", "/Game/HoldTheLine/Units/ContinentalLightDragoon", "A_ContinentalLightDragoon_Sit", "/Game/HoldTheLine/Units/ContinentalLightDragoon/SK_ContinentalLightDragoon_Skeleton.SK_ContinentalLightDragoon_Skeleton"),
    ("british_dragoon_idle.fbx", "/Game/HoldTheLine/Units/BritishDragoon", "A_BritishDragoon_Idle", "/Game/HoldTheLine/Units/BritishDragoon/SK_BritishDragoon_Skeleton.SK_BritishDragoon_Skeleton"),
    ("british_dragoon_sit.fbx", "/Game/HoldTheLine/Units/BritishDragoon", "A_BritishDragoon_Sit", "/Game/HoldTheLine/Units/BritishDragoon/SK_BritishDragoon_Skeleton.SK_BritishDragoon_Skeleton"),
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


def import_anim(src, dest_path, dest_name, skeleton_path):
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
    if not asset_lib.does_directory_exist(dest_path):
        return ""
    for path in asset_lib.list_assets(dest_path, recursive=True, include_folder=False):
        loaded = asset_lib.load_asset(path)
        if loaded and loaded.get_class().get_name() == class_name and preferred_name.lower() in path.lower():
            return path
    return ""


lines = []
asset_lib = unreal.EditorAssetLibrary

for filename, dest_path, dest_name in UNITS:
    src = os.path.join(UNIT_DIR, filename)
    if not os.path.isfile(src):
        lines.append("MISSING " + src)
        continue
    paths = import_fbx(src, dest_path, dest_name)
    found = find_asset(dest_path, "SkeletalMesh", dest_name)
    if found and dest_name not in found:
        target = "{}/{}".format(dest_path, dest_name)
        if not asset_lib.does_asset_exist(target):
            asset_lib.rename_asset(found.split(".")[0], target)
            found = target + "." + dest_name
    bounds = ""
    if found:
        mesh = asset_lib.load_asset(found)
        if mesh:
            try:
                box = mesh.get_bounds()
                bounds = " origin={} extent={}".format(box.origin, box.box_extent)
            except Exception as exc:
                bounds = " " + str(exc)
    lines.append("UNIT {} => {} | {}{}".format(filename, paths, found, bounds))

for filename, dest_path, dest_name, skeleton_path in ANIMS:
    src = os.path.join(ANIM_DIR, filename)
    if not os.path.isfile(src):
        lines.append("MISSING " + src)
        continue
    paths = import_anim(src, dest_path, dest_name, skeleton_path)
    found = find_asset(dest_path, "AnimSequence", dest_name)
    if found and dest_name not in found:
        target = "{}/{}".format(dest_path, dest_name)
        if not asset_lib.does_asset_exist(target):
            asset_lib.rename_asset(found.split(".")[0], target)
            found = target + "." + dest_name
    length = ""
    if found:
        anim = asset_lib.load_asset(found)
        if anim:
            try:
                length = str(anim.get_play_length())
            except Exception as exc:
                length = str(exc)
    lines.append("ANIM {} => {} | {} len={}".format(filename, paths, found, length))

asset_lib.save_directory("/Game/HoldTheLine/Units")
with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line dragoon import complete")
