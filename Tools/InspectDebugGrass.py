import unreal

mat = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/M_HTL_GrassDebug.M_HTL_GrassDebug")
lines = []
if not mat:
    lines.append("MISSING")
else:
    lines.append("CLASS {}".format(mat.get_class().get_name()))
    try:
        lines.append("ATTR {}".format(mat.get_editor_property("use_material_attributes")))
    except Exception as exc:
        lines.append("ATTR_ERR {}".format(exc))
    try:
        exprs = unreal.MaterialEditingLibrary.get_material_expressions(mat)
        lines.append("EXPR_COUNT {}".format(len(exprs)))
        for expr in exprs:
            lines.append("EXPR {}".format(expr.get_class().get_name()))
    except Exception as exc:
        lines.append("EXPR_ERR {}".format(exc))
    try:
        stats = unreal.MaterialEditingLibrary.get_statistics(mat)
        lines.append("STATS v={} p={}".format(stats.num_vertex_shader_instructions, stats.num_pixel_shader_instructions))
    except Exception as exc:
        lines.append("STATS_ERR {}".format(exc))

wind = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/M_HTL_Grass.M_HTL_Grass")
if wind:
    try:
        exprs = unreal.MaterialEditingLibrary.get_material_expressions(wind)
        lines.append("WIND_EXPR_COUNT {}".format(len(exprs)))
    except Exception as exc:
        lines.append("WIND_EXPR_ERR {}".format(exc))

mesh = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/SM_HTL_Grass_A.SM_HTL_Grass_A")
if mesh:
    try:
        lines.append("MESH_MAT {}".format(mesh.get_material(0).get_path_name()))
    except Exception as exc:
        lines.append("MESH_MAT_ERR {}".format(exc))

path = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_debug_inspect.txt"
with open(path, "w", encoding="utf-8") as out:
    out.write("\n".join(lines) + "\n")
for line in lines:
    unreal.log(line)
