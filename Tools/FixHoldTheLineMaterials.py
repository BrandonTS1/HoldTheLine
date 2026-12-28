import unreal

MATERIAL_PATHS = [
    "/Game/HoldTheLine/Units/ContinentalRegular/Material_0.Material_0",
    "/Game/HoldTheLine/Units/BritishLineInfantry/Material_0.Material_0",
    "/Game/HoldTheLine/Units/ContinentalMilitiaman/Material_0.Material_0",
    "/Game/HoldTheLine/Units/BritishCampFollower/Material_0.Material_0",
]

asset_lib = unreal.EditorAssetLibrary
lines = []
for path in MATERIAL_PATHS:
    if not asset_lib.does_asset_exist(path):
        lines.append("MISSING " + path)
        continue
    material = asset_lib.load_asset(path)
    material.set_editor_property("used_with_skeletal_mesh", True)
    try:
        unreal.MaterialEditingLibrary.recompile_material(material)
    except Exception as exc:
        lines.append("RECOMPILE {} {}".format(path, exc))
    asset_lib.save_asset(path)
    flag = material.get_editor_property("used_with_skeletal_mesh")
    lines.append("FIXED {} used_with_skeletal_mesh={}".format(path, flag))

out = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\material_fix.txt"
with open(out, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line material usage flags updated")
