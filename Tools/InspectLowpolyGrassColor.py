import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\lowpoly_grass_color.txt"
lines = []

mat = unreal.EditorAssetLibrary.load_asset("/Game/PN_LowpolyGras/Materials/MA_lowpolyGrass.MA_lowpolyGrass")
lines.append("master={}".format(bool(mat)))
if mat:
    for prop_name in (
        "MP_BASE_COLOR",
        "MP_EMISSIVE_COLOR",
        "MP_SUBSURFACE_COLOR",
        "MP_OPACITY_MASK",
        "MP_WORLD_POSITION_OFFSET",
    ):
        try:
            prop = getattr(unreal.MaterialProperty, prop_name)
            node = unreal.MaterialEditingLibrary.get_material_property_input_node(mat, prop)
            lines.append("{} node={}".format(prop_name, node.get_class().get_name() if node else "None"))
            if node:
                for p in ("parameter_name", "desc", "const_a", "texture"):
                    try:
                        lines.append("  {}={}".format(p, node.get_editor_property(p)))
                    except Exception:
                        pass
        except Exception as exc:
            lines.append("{} ERR {}".format(prop_name, exc))

# Try listing expressions via MaterialEditingLibrary
try:
    exprs = unreal.MaterialEditingLibrary.get_material_expressions(mat) if hasattr(unreal.MaterialEditingLibrary, "get_material_expressions") else None
    lines.append("get_material_expressions={}".format(exprs is not None))
except Exception as exc:
    lines.append("exprlist ERR {}".format(exc))

# Texture info
for path in (
    "/Game/PN_LowpolyGras/Textures/Grass_01/Grass_01_Brush_01_Vec.Grass_01_Brush_01_Vec",
    "/Game/PN_LowpolyGras/Textures/single_Vec.single_Vec",
):
    tex = unreal.EditorAssetLibrary.load_asset(path)
    lines.append("TEX {} loaded={}".format(path, bool(tex)))

# Mesh material slots and used textures via asset registry dependencies
asset_reg = unreal.AssetRegistryHelpers.get_asset_registry()
deps = asset_reg.get_dependencies("/Game/PN_LowpolyGras/Materials/MA_lowpolyGrass", unreal.AssetRegistryDependencyOptions())
lines.append("MASTER DEPS")
if deps:
    for d in deps:
        lines.append("  {}".format(d))

mi_deps = asset_reg.get_dependencies("/Game/PN_LowpolyGras/Materials/Grass_01/Grass_01_Brush_01_Mat", unreal.AssetRegistryDependencyOptions())
lines.append("MI DEPS")
if mi_deps:
    for d in mi_deps:
        lines.append("  {}".format(d))

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Wrote " + OUT)
