import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\lowpoly_grass_inspect.txt"
lines = []

MESHES = [
    "/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_01.grass_01_Brush_01",
    "/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_02.grass_01_Brush_02",
    "/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_Brush_03.grass_01_Brush_03",
    "/Game/PN_LowpolyGras/Meshes/Grass_01/grass_01_single_001.grass_01_single_001",
    "/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_Brush_01.grass_02_Brush_01",
    "/Game/PN_LowpolyGras/Meshes/Grass_02/grass_02_single_01.grass_02_single_01",
    "/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_Brush_01.grass_03_Brush_01",
    "/Game/PN_LowpolyGras/Meshes/Grass_03/grass_03_single_01.grass_03_single_01",
    "/Game/PN_LowpolyGras/Meshes/Grass_04/grass_04_Brush_01.grass_04_Brush_01",
    "/Game/PN_LowpolyGras/Meshes/Grass_04/grass_04_single_01.grass_04_single_01",
    "/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_brush_01.grass_05_brush_01",
    "/Game/PN_LowpolyGras/Meshes/Grass_05/grass_05_single_01.grass_05_single_01",
]

MATS = [
    "/Game/PN_LowpolyGras/Materials/MA_lowpolyGrass.MA_lowpolyGrass",
    "/Game/PN_LowpolyGras/Materials/singleGrass_Mat.singleGrass_Mat",
    "/Game/PN_LowpolyGras/Materials/PN_WindParameters.PN_WindParameters",
    "/Game/PN_LowpolyGras/Materials/Grass_01/Grass_01_Brush_01_Mat.Grass_01_Brush_01_Mat",
    "/Game/PN_LowpolyGras/Materials/Grass_02/Grass_02_Brush_01_Mat.Grass_02_Brush_01_Mat",
    "/Game/PN_LowpolyGras/Materials/Grass_03/Grass_03_Brush_01_Mat.Grass_03_Brush_01_Mat",
    "/Game/PN_LowpolyGras/Materials/Grass_04/Grass_04_Brush_01_Mat.Grass_04_Brush_01_Mat",
    "/Game/PN_LowpolyGras/Materials/Grass_05/Grass_05_Brush_01_Mat.Grass_05_Brush_01_Mat",
    "/Game/PN_LowpolyGras/Materials/MaterialFunctions/PN_WindAnimation.PN_WindAnimation",
    "/Game/PN_LowpolyGras/Materials/MaterialFunctions/PN_AnimationShader.PN_AnimationShader",
]


def dump_params(mat, indent="  "):
    try:
        scalars = list(unreal.MaterialEditingLibrary.get_scalar_parameter_names(mat))
        vectors = list(unreal.MaterialEditingLibrary.get_vector_parameter_names(mat))
        textures = list(unreal.MaterialEditingLibrary.get_texture_parameter_names(mat))
        lines.append("{}scalars={}".format(indent, scalars))
        lines.append("{}vectors={}".format(indent, vectors))
        lines.append("{}textures={}".format(indent, textures))
        for name in scalars:
            try:
                val = unreal.MaterialEditingLibrary.get_material_default_scalar_parameter_value(mat, name)
                lines.append("{}  scalar {}={}".format(indent, name, val))
            except Exception:
                try:
                    val = mat.get_scalar_parameter_value(name)
                    lines.append("{}  scalar {}={}".format(indent, name, val))
                except Exception as exc:
                    lines.append("{}  scalar {} ERR {}".format(indent, name, exc))
        for name in vectors:
            try:
                val = unreal.MaterialEditingLibrary.get_material_default_vector_parameter_value(mat, name)
                lines.append("{}  vector {}={}".format(indent, name, val))
            except Exception:
                try:
                    val = mat.get_vector_parameter_value(name)
                    lines.append("{}  vector {}={}".format(indent, name, val))
                except Exception as exc:
                    lines.append("{}  vector {} ERR {}".format(indent, name, exc))
    except Exception as exc:
        lines.append("{}params ERR {}".format(indent, exc))


for path in MESHES:
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    lines.append("MESH {} loaded={}".format(path, bool(mesh)))
    if not mesh:
        continue
    try:
        bounds = mesh.get_bounds()
        origin = bounds.origin
        extent = bounds.box_extent
        lines.append("  origin=({:.2f},{:.2f},{:.2f}) extent=({:.2f},{:.2f},{:.2f}) size=({:.2f},{:.2f},{:.2f})".format(
            origin.x, origin.y, origin.z, extent.x, extent.y, extent.z,
            extent.x * 2.0, extent.y * 2.0, extent.z * 2.0))
    except Exception as exc:
        lines.append("  bounds ERR {}".format(exc))
    try:
        nanite = mesh.get_editor_property("nanite_settings")
        lines.append("  nanite={}".format(nanite))
    except Exception as exc:
        lines.append("  nanite ERR {}".format(exc))
    try:
        mats = mesh.get_editor_property("static_materials")
        for i, slot in enumerate(mats):
            iface = slot.get_editor_property("material_interface")
            lines.append("  slot{}={}".format(i, iface.get_path_name() if iface else "None"))
    except Exception as exc:
        lines.append("  mats ERR {}".format(exc))
    try:
        lods = mesh.get_num_lods()
        lines.append("  lods={}".format(lods))
        for lod in range(lods):
            try:
                verts = mesh.get_num_vertices(lod)
                tris = mesh.get_num_triangles(lod)
                lines.append("  lod{} verts={} tris={}".format(lod, verts, tris))
            except Exception as exc:
                lines.append("  lod{} ERR {}".format(lod, exc))
    except Exception as exc:
        lines.append("  lods ERR {}".format(exc))

for path in MATS:
    mat = unreal.EditorAssetLibrary.load_asset(path)
    lines.append("MAT {} loaded={} class={}".format(path, bool(mat), mat.get_class().get_name() if mat else "None"))
    if not mat:
        continue
    try:
        parent = mat.get_editor_property("parent")
        lines.append("  parent={}".format(parent.get_path_name() if parent else "None"))
    except Exception:
        pass
    for prop in ("blend_mode", "two_sided", "shading_model", "used_with_instanced_static_meshes", "used_with_nanite"):
        try:
            lines.append("  {}={}".format(prop, mat.get_editor_property(prop)))
        except Exception:
            pass
    dump_params(mat)

# list remaining brush meshes quickly
asset_reg = unreal.AssetRegistryHelpers.get_asset_registry()
assets = asset_reg.get_assets_by_path("/Game/PN_LowpolyGras/Meshes", True)
lines.append("ALL_MESHES count={}".format(len(assets)))
for asset in assets:
    lines.append("  {}".format(asset.package_name))

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Wrote " + OUT)
