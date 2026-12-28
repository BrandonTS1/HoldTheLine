import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\building_material_parents.txt"
PATHS = [
    "/Game/HoldTheLine/Buildings/ContinentalHeadquarters/continental_headquarters_material_0.continental_headquarters_material_0",
    "/Game/HoldTheLine/Buildings/BritishHeadquarters/british_headquarters_material_0.british_headquarters_material_0",
    "/Game/HoldTheLine/Buildings/Farm/farm_material_0.farm_material_0",
    "/Game/HoldTheLine/Terrain/M_MassachusettsGround.M_MassachusettsGround",
]
lines = []
for path in PATHS:
    mat = unreal.EditorAssetLibrary.load_asset(path)
    lines.append("MAT {} loaded={} class={}".format(path, bool(mat), mat.get_class().get_name() if mat else "None"))
    if not mat:
        continue
    try:
        parent = mat.get_editor_property("parent")
        lines.append("  parent={}".format(parent.get_path_name() if parent else "None"))
        if parent:
            for prop in ["used_with_nanite", "used_with_skeletal_mesh", "two_sided", "blend_mode"]:
                try:
                    lines.append("  parent.{}={}".format(prop, parent.get_editor_property(prop)))
                except Exception as exc:
                    lines.append("  parent.{} ERR {}".format(prop, exc))
    except Exception as exc:
        lines.append("  parent ERR {}".format(exc))
    for prop in ["used_with_nanite", "two_sided", "blend_mode"]:
        try:
            lines.append("  {}={}".format(prop, mat.get_editor_property(prop)))
        except Exception:
            pass

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Wrote " + OUT)
