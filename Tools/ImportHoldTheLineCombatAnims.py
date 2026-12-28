import os
import unreal

ANIM_DIR = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units\Anims"
MANIFEST = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\combat_anim_import_manifest.txt"

ANIMS = [
    ("continental_regular_draw_shoot.fbx", "/Game/HoldTheLine/Units/ContinentalRegular", "A_ContinentalRegular_DrawShoot", "/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular_Skeleton.SK_ContinentalRegular_Skeleton"),
    ("continental_regular_aim.fbx", "/Game/HoldTheLine/Units/ContinentalRegular", "A_ContinentalRegular_Aim", "/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular_Skeleton.SK_ContinentalRegular_Skeleton"),
    ("continental_regular_reload.fbx", "/Game/HoldTheLine/Units/ContinentalRegular", "A_ContinentalRegular_Reload", "/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular_Skeleton.SK_ContinentalRegular_Skeleton"),
    ("british_line_infantry_draw_shoot.fbx", "/Game/HoldTheLine/Units/BritishLineInfantry", "A_BritishLineInfantry_DrawShoot", "/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry_Skeleton.SK_BritishLineInfantry_Skeleton"),
    ("british_line_infantry_aim.fbx", "/Game/HoldTheLine/Units/BritishLineInfantry", "A_BritishLineInfantry_Aim", "/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry_Skeleton.SK_BritishLineInfantry_Skeleton"),
    ("british_line_infantry_reload.fbx", "/Game/HoldTheLine/Units/BritishLineInfantry", "A_BritishLineInfantry_Reload", "/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry_Skeleton.SK_BritishLineInfantry_Skeleton"),
    ("continental_militiaman_draw_shoot.fbx", "/Game/HoldTheLine/Units/ContinentalMilitiaman", "A_ContinentalMilitiaman_DrawShoot", "/Game/HoldTheLine/Units/ContinentalMilitiaman/SK_ContinentalMilitiaman_Skeleton.SK_ContinentalMilitiaman_Skeleton"),
    ("continental_militiaman_aim.fbx", "/Game/HoldTheLine/Units/ContinentalMilitiaman", "A_ContinentalMilitiaman_Aim", "/Game/HoldTheLine/Units/ContinentalMilitiaman/SK_ContinentalMilitiaman_Skeleton.SK_ContinentalMilitiaman_Skeleton"),
    ("continental_militiaman_reload.fbx", "/Game/HoldTheLine/Units/ContinentalMilitiaman", "A_ContinentalMilitiaman_Reload", "/Game/HoldTheLine/Units/ContinentalMilitiaman/SK_ContinentalMilitiaman_Skeleton.SK_ContinentalMilitiaman_Skeleton"),
    ("british_camp_follower_draw_shoot.fbx", "/Game/HoldTheLine/Units/BritishCampFollower", "A_BritishCampFollower_DrawShoot", "/Game/HoldTheLine/Units/BritishCampFollower/SK_BritishCampFollower_Skeleton.SK_BritishCampFollower_Skeleton"),
    ("british_camp_follower_aim.fbx", "/Game/HoldTheLine/Units/BritishCampFollower", "A_BritishCampFollower_Aim", "/Game/HoldTheLine/Units/BritishCampFollower/SK_BritishCampFollower_Skeleton.SK_BritishCampFollower_Skeleton"),
    ("british_camp_follower_reload.fbx", "/Game/HoldTheLine/Units/BritishCampFollower", "A_BritishCampFollower_Reload", "/Game/HoldTheLine/Units/BritishCampFollower/SK_BritishCampFollower_Skeleton.SK_BritishCampFollower_Skeleton"),
]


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
    for path in asset_lib.list_assets(dest_path, recursive=True, include_folder=False):
        loaded = asset_lib.load_asset(path)
        if loaded and loaded.get_class().get_name() == class_name and preferred_name.lower() in path.lower():
            return path
    return ""


lines = []
asset_lib = unreal.EditorAssetLibrary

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
    skeleton = ""
    if found:
        anim = asset_lib.load_asset(found)
        if anim:
            try:
                length = str(anim.get_play_length())
                skeleton = str(anim.get_editor_property("skeleton"))
            except Exception as exc:
                length = str(exc)
    lines.append("ANIM {} => {} | {} len={} skel={}".format(filename, paths, found, length, skeleton))

asset_lib.save_directory("/Game/HoldTheLine")
with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line combat animation import complete")
