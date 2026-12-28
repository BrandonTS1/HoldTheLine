import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\lowpoly_grass_wind.txt"
lines = []

# Remaining brush bounds
MESHES = [
    "/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_04.grass_01_Brush_04",
    "/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_05.grass_01_Brush_05",
    "/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_06.grass_01_Brush_06",
    "/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_02.grass_02_Brush_02",
    "/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_04.grass_02_Brush_04",
    "/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_Brush_03.grass_03_Brush_03",
    "/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_Brush_05.grass_03_Brush_05",
    "/Game/PN_LowpolyGras/Meshes/Grass_04/grass_04_Brush_02.grass_04_Brush_02",
    "/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_brush_03.grass_05_brush_03",
    "/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_brush_05.grass_05_brush_05",
]
for path in MESHES:
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    if not mesh:
        lines.append("MISSING " + path)
        continue
    bounds = mesh.get_bounds()
    o, e = bounds.origin, bounds.box_extent
    lines.append("MESH {} size=({:.1f},{:.1f},{:.1f}) originZ={:.1f} minZ={:.1f}".format(
        path.split("/")[-1], e.x * 2, e.y * 2, e.z * 2, o.z, o.z - e.z))
    try:
        subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        lines.append("  verts={} tris={}".format(
            subsystem.get_number_verts(mesh, 0) if hasattr(subsystem, "get_number_verts") else "n/a",
            unreal.EditorStaticMeshLibrary.get_number_verts(mesh, 0) if hasattr(unreal, "EditorStaticMeshLibrary") else "n/a"))
    except Exception as exc:
        lines.append("  count ERR {}".format(exc))
    try:
        lines.append("  lod0_verts={}".format(unreal.EditorStaticMeshLibrary.get_number_verts(mesh, 0)))
    except Exception as exc:
        lines.append("  lod0 ERR {}".format(exc))

# MPC
mpc = unreal.EditorAssetLibrary.load_asset("/Game/PN_LowpolyGras/Materials/PN_WindParameters.PN_WindParameters")
lines.append("MPC loaded={}".format(bool(mpc)))
if mpc:
    try:
        scalars = mpc.get_editor_property("scalar_parameters")
        vectors = mpc.get_editor_property("vector_parameters")
        for p in scalars:
            lines.append("  scalar {} default={}".format(p.get_editor_property("parameter_name"), p.get_editor_property("default_value")))
        for p in vectors:
            lines.append("  vector {} default={}".format(p.get_editor_property("parameter_name"), p.get_editor_property("default_value")))
    except Exception as exc:
        lines.append("  mpc ERR {}".format(exc))
        lines.append("  dir=" + ",".join([n for n in dir(mpc) if "param" in n.lower() or "scalar" in n.lower() or "vector" in n.lower()]))

# Material graph wind clues
mat = unreal.EditorAssetLibrary.load_asset("/Game/PN_LowpolyGras/Materials/MA_lowpolyGrass.MA_lowpolyGrass")
lines.append("MASTER loaded={}".format(bool(mat)))
if mat:
    try:
        exprs = mat.get_editor_property("expressions")
        lines.append("  expressions={}".format(len(exprs)))
        for expr in exprs:
            cls = expr.get_class().get_name()
            extra = ""
            for prop in ("parameter_name", "collection", "material_function", "desc", "const_a", "const_b"):
                try:
                    val = expr.get_editor_property(prop)
                    if val:
                        extra += " {}={}".format(prop, val)
                except Exception:
                    pass
            if any(k in cls.lower() for k in ("wind", "time", "collection", "function", "worldposition", "panner", "sine")) or extra:
                lines.append("  EXPR {}{}".format(cls, extra))
    except Exception as exc:
        lines.append("  expr ERR {}".format(exc))
    try:
        wpo = unreal.MaterialEditingLibrary.get_material_property_input_node(mat, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
        lines.append("  WPO node={}".format(wpo.get_class().get_name() if wpo else "None"))
    except Exception as exc:
        lines.append("  WPO ERR {}".format(exc))

# Check a material instance texture assignments
mi = unreal.EditorAssetLibrary.load_asset("/Game/PN_LowpolyGras/Materials/Grass_01/Grass_01_Brush_01_Mat.Grass_01_Brush_01_Mat")
if mi:
    for name in ("WindTurbulenceVectorAndGustMagnitude", "X-Vector And X-Extent Texture", "Position and Index Texture"):
        try:
            tex = mi.get_texture_parameter_value(name)
            lines.append("MI tex {}={}".format(name, tex.get_path_name() if tex else "None"))
        except Exception as exc:
            lines.append("MI tex {} ERR {}".format(name, exc))

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Wrote " + OUT)
