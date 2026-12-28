import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\combat_material_graph.txt"
PATHS = [
    "/Game/HoldTheLine/Units/ContinentalRegular/M_ContinentalRegular_Combat.M_ContinentalRegular_Combat",
    "/Game/HoldTheLine/Units/ContinentalRegular/M_ContinentalRegular_Musket.M_ContinentalRegular_Musket",
    "/Game/HoldTheLine/Units/ContinentalRegular/Material_0.Material_0",
    "/Game/HoldTheLine/FX/M_MusketSmoke.M_MusketSmoke",
]
lines = []

def log(msg):
    lines.append(str(msg))

for path in PATHS:
    mat = unreal.EditorAssetLibrary.load_asset(path)
    log("=== {} ===".format(path))
    if not mat:
        continue
    exprs = []
    for prop in ["expressions", "editor_only_data"]:
        try:
            value = mat.get_editor_property(prop)
            log("  prop {} = {}".format(prop, value))
        except Exception as exc:
            log("  prop {} err {}".format(prop, exc))
    try:
        editor_data = mat.get_editor_property("editor_only_data")
        exprs = editor_data.get_editor_property("expression_collection").get_editor_property("expressions")
    except Exception as exc:
        log("  collection_err {}".format(exc))
        try:
            exprs = mat.get_editor_property("expressions")
        except Exception as exc2:
            log("  expressions_err {}".format(exc2))
    log("  expr_count={}".format(len(exprs) if exprs else 0))
    for expr in exprs or []:
        log("  {} {}".format(expr.get_class().get_name(), expr.get_name()))
        for p in ["texture", "parameter_name", "sampler_type", "default_value", "constant"]:
            try:
                log("    {}={}".format(p, expr.get_editor_property(p)))
            except Exception:
                pass
    for prop_name, mat_prop in [
        ("base", unreal.MaterialProperty.MP_BASE_COLOR),
        ("opacity_mask", unreal.MaterialProperty.MP_OPACITY_MASK),
        ("emissive", unreal.MaterialProperty.MP_EMISSIVE_COLOR),
        ("opacity", unreal.MaterialProperty.MP_OPACITY),
    ]:
        try:
            node = unreal.MaterialEditingLibrary.get_material_property_input_node(mat, mat_prop)
            log("  input {} -> {}".format(prop_name, node))
        except Exception as exc:
            log("  input {} err {}".format(prop_name, exc))

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
