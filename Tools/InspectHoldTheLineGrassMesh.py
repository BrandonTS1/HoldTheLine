import unreal

lines = []
for name in ["SM_HTL_Grass_A"]:
    mesh = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/{0}.{0}".format(name))
    lines.append("MESH " + name)
    try:
        lines.append("MAT " + str(mesh.get_material(0)))
    except Exception as exc:
        lines.append("MAT_ERR " + str(exc))
    try:
        lod = mesh.get_editor_property("source_models")
        lines.append("SOURCE " + str(lod))
    except Exception as exc:
        lines.append("SOURCE_ERR " + str(exc))
    for prop in (
        "light_map_resolution",
        "allow_cpu_access",
    ):
        try:
            lines.append("{} {}".format(prop, mesh.get_editor_property(prop)))
        except Exception as exc:
            lines.append("{} ERR {}".format(prop, exc))
    try:
        desc = unreal.EditorStaticMeshLibrary
        lines.append("LIB " + ",".join([p for p in dir(desc) if "vert" in p.lower() or "normal" in p.lower() or "color" in p.lower() or "lod" in p.lower()][:40]))
    except Exception as exc:
        lines.append("LIB_ERR " + str(exc))
    try:
        subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        lines.append("SUB " + ",".join([p for p in dir(subsystem) if "vert" in p.lower() or "normal" in p.lower() or "color" in p.lower()][:40]))
    except Exception as exc:
        lines.append("SUB_ERR " + str(exc))

path = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_mesh_inspect.txt"
with open(path, "w", encoding="utf-8") as out:
    out.write("\n".join(lines) + "\n")
for line in lines:
    unreal.log(line)
