import unreal

MANIFEST = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\anim_inspect_manifest.txt"
ANIMS = [
    "/Game/HoldTheLine/Units/ContinentalRegular/A_ContinentalRegular_Walk.A_ContinentalRegular_Walk",
    "/Game/HoldTheLine/Units/BritishLineInfantry/A_BritishLineInfantry_Walk.A_BritishLineInfantry_Walk",
    "/Game/HoldTheLine/Units/ContinentalMilitiaman/A_ContinentalMilitiaman_Walk.A_ContinentalMilitiaman_Walk",
    "/Game/HoldTheLine/Units/BritishCampFollower/A_BritishCampFollower_Walk.A_BritishCampFollower_Walk",
]
MESHES = [
    "/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular.SK_ContinentalRegular",
    "/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry.SK_BritishLineInfantry",
    "/Game/HoldTheLine/Units/ContinentalMilitiaman/SK_ContinentalMilitiaman.SK_ContinentalMilitiaman",
    "/Game/HoldTheLine/Units/BritishCampFollower/SK_BritishCampFollower.SK_BritishCampFollower",
]

lines = []
for path in ANIMS:
    anim = unreal.EditorAssetLibrary.load_asset(path)
    if not anim:
        lines.append("MISSING " + path)
        continue
    skeleton = anim.get_editor_property("skeleton")
    length = anim.get_play_length() if hasattr(anim, "get_play_length") else anim.sequence_length
    lines.append("ANIM {} length={} skeleton={}".format(path, length, skeleton.get_path_name() if skeleton else "None"))

for path in MESHES:
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    if not mesh:
        lines.append("MISSING " + path)
        continue
    skeleton = mesh.get_editor_property("skeleton")
    lines.append("MESH {} skeleton={}".format(path, skeleton.get_path_name() if skeleton else "None"))

with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line animation inspect complete")
