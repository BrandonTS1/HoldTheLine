import unreal

MATERIAL_PATHS = [
    "/Game/HoldTheLine/Units/ContinentalRegular/Material_0.Material_0",
    "/Game/HoldTheLine/Units/BritishLineInfantry/Material_0.Material_0",
    "/Game/HoldTheLine/Units/ContinentalMilitiaman/Material_0.Material_0",
    "/Game/HoldTheLine/Units/BritishCampFollower/Material_0.Material_0",
]

lines = []
for path in MATERIAL_PATHS:
    material = unreal.EditorAssetLibrary.load_asset(path)
    if not material:
        lines.append("MISSING " + path)
        continue
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_skeletal_mesh", True)
    try:
        unreal.MaterialEditingLibrary.recompile_material(material)
    except Exception as exc:
        lines.append("RECOMPILE {} {}".format(path, exc))
    unreal.EditorAssetLibrary.save_asset(path)
    lines.append("FIXED {} two_sided={} skeletal={}".format(
        path,
        material.get_editor_property("two_sided"),
        material.get_editor_property("used_with_skeletal_mesh"),
    ))

out = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\unit_material_twosided.txt"
with open(out, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Unit materials set to two-sided")
