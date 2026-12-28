import unreal

MANIFEST = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\resource_material_manifest.txt"
PATHS = [
    "/Game/HoldTheLine/Resources/Trees/leafsGreen.leafsGreen",
    "/Game/HoldTheLine/Resources/Trees/woodBark.woodBark",
    "/Game/HoldTheLine/Resources/Trees/leafsDark.leafsDark",
    "/Game/HoldTheLine/Resources/Trees/woodBarkDark.woodBarkDark",
    "/Game/HoldTheLine/Resources/Food/Yellow.Yellow",
    "/Game/HoldTheLine/Resources/Food/DarkGreen2.DarkGreen2",
    "/Game/HoldTheLine/Resources/Powder/colormap1.colormap1",
]

lines = []
for path in PATHS:
    mat = unreal.EditorAssetLibrary.load_asset(path)
    if not mat:
        lines.append("MISSING " + path)
        continue
    lines.append("MAT {} class={}".format(path, mat.get_class().get_name()))
    for prop in ["blend_mode", "shading_model", "two_sided", "used_with_nanite"]:
        try:
            lines.append("  {}={}".format(prop, mat.get_editor_property(prop)))
        except Exception as exc:
            lines.append("  {} ERR {}".format(prop, exc))
    if isinstance(mat, unreal.MaterialInstanceConstant) or mat.get_class().get_name() == "MaterialInstanceConstant":
        try:
            parent = mat.get_editor_property("parent")
            lines.append("  parent={}".format(parent.get_path_name() if parent else "None"))
        except Exception as exc:
            lines.append("  parent ERR {}".format(exc))
        try:
            vectors = mat.get_editor_property("vector_parameter_values")
            for entry in vectors:
                info = entry.get_editor_property("parameter_info")
                value = entry.get_editor_property("parameter_value")
                lines.append("  vec {}={}".format(info.get_editor_property("name"), value))
        except Exception as exc:
            lines.append("  vectors ERR {}".format(exc))
        try:
            scalars = mat.get_editor_property("scalar_parameter_values")
            for entry in scalars:
                info = entry.get_editor_property("parameter_info")
                value = entry.get_editor_property("parameter_value")
                lines.append("  scalar {}={}".format(info.get_editor_property("name"), value))
        except Exception as exc:
            lines.append("  scalars ERR {}".format(exc))
        try:
            textures = mat.get_editor_property("texture_parameter_values")
            for entry in textures:
                info = entry.get_editor_property("parameter_info")
                value = entry.get_editor_property("parameter_value")
                lines.append("  tex {}={}".format(info.get_editor_property("name"), value.get_path_name() if value else "None"))
        except Exception as exc:
            lines.append("  textures ERR {}".format(exc))

with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line resource material inspect complete")
