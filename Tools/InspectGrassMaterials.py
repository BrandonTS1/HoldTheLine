import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_material_params.txt"
PATHS = [
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/MI_Grass_12.MI_Grass_12",
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/M_Material_Grass_1.M_Material_Grass_1",
    "/Game/Light_Foliage/Materials/MI_Grass_01.MI_Grass_01",
    "/Game/Light_Foliage/Materials/Master_Materials/M_Master_Foliage.M_Master_Foliage",
]
lines = []
for path in PATHS:
    mat = unreal.EditorAssetLibrary.load_asset(path)
    lines.append("MAT {} loaded={}".format(path, bool(mat)))
    if not mat:
        continue
    try:
        scalars = unreal.MaterialEditingLibrary.get_scalar_parameter_names(mat)
        vectors = unreal.MaterialEditingLibrary.get_vector_parameter_names(mat)
        textures = unreal.MaterialEditingLibrary.get_texture_parameter_names(mat)
        lines.append("  scalars={}".format(list(scalars)))
        lines.append("  vectors={}".format(list(vectors)))
        lines.append("  textures={}".format(list(textures)))
    except Exception as exc:
        lines.append("  params ERR {}".format(exc))
    try:
        parent = mat.get_editor_property("parent")
        lines.append("  parent={}".format(parent.get_path_name() if parent else "None"))
    except Exception:
        pass

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Wrote " + OUT)
