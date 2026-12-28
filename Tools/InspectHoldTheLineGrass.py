import unreal

mat = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/M_HTL_Grass.M_HTL_Grass")
lines = []
if mat:
    lines.append("MAT " + mat.get_name())
    for prop in (
        "shading_model",
        "two_sided",
        "use_material_attributes",
        "always_evaluate_world_position_offset",
        "max_world_position_offset_displacement",
    ):
        try:
            lines.append("{} {}".format(prop, mat.get_editor_property(prop)))
        except Exception as exc:
            lines.append("{} ERR {}".format(prop, exc))
    try:
        lines.append("STATS " + str(unreal.MaterialEditingLibrary.get_statistics(mat)))
    except Exception as exc:
        lines.append("STATS_ERR " + str(exc))
    for name in (
        "is_using_world_position_offset",
        "get_relevance",
    ):
        if hasattr(mat, name):
            lines.append("HAS " + name)

mesh = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/SM_HTL_Grass_A.SM_HTL_Grass_A")
if mesh:
    lines.append("MESH_MAT " + str(mesh.get_material(0)))
    try:
        subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        lines.append("UV_CHANNELS {}".format(subsystem.get_num_uv_channels(mesh, 0) if hasattr(subsystem, "get_num_uv_channels") else "n/a"))
    except Exception as exc:
        lines.append("UV_ERR " + str(exc))
    try:
        lines.append("VERTS {}".format(mesh.get_num_vertices(0) if hasattr(mesh, "get_num_vertices") else "n/a"))
    except Exception as exc:
        lines.append("VERTS_ERR " + str(exc))

path = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_inspect.txt"
with open(path, "w", encoding="utf-8") as out:
    out.write("\n".join(lines) + "\n")
for line in lines:
    unreal.log(line)
