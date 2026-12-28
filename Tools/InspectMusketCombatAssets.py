import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\musket_combat_inspect.txt"
PATHS = [
    "/Game/HoldTheLine/Units/ContinentalRegular/M_ContinentalRegular_Combat.M_ContinentalRegular_Combat",
    "/Game/HoldTheLine/Units/ContinentalRegular/M_ContinentalRegular_Musket.M_ContinentalRegular_Musket",
    "/Game/HoldTheLine/Units/ContinentalRegular/SM_ContinentalRegular_Musket.SM_ContinentalRegular_Musket",
    "/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular.SK_ContinentalRegular",
    "/Game/HoldTheLine/Units/ContinentalRegular/Material_0.Material_0",
    "/Game/HoldTheLine/Units/BritishLineInfantry/M_BritishLineInfantry_Combat.M_BritishLineInfantry_Combat",
    "/Game/HoldTheLine/FX/M_MusketSmoke.M_MusketSmoke",
]
lines = []

def log(msg):
    lines.append(str(msg))
    unreal.log(str(msg))

for path in PATHS:
    asset = unreal.EditorAssetLibrary.load_asset(path)
    log("ASSET {} loaded={} class={}".format(path, bool(asset), asset.get_class().get_name() if asset else "None"))
    if not asset:
        continue
    for prop in ["blend_mode", "two_sided", "used_with_skeletal_mesh", "shading_model"]:
        try:
            log("  {}={}".format(prop, asset.get_editor_property(prop)))
        except Exception:
            pass
    if hasattr(asset, "get_bounds"):
        try:
            bounds = asset.get_bounds()
            log("  origin={} extent={}".format(bounds.origin, bounds.box_extent))
        except Exception as exc:
            log("  bounds_err={}".format(exc))
    try:
        mats = asset.get_editor_property("materials")
        for i, mat in enumerate(mats):
            log("  skel_mat[{}]={}".format(i, mat))
    except Exception:
        pass
    try:
        exprs = unreal.MaterialEditingLibrary.get_material_expressions(asset) if hasattr(unreal.MaterialEditingLibrary, "get_material_expressions") else []
        log("  expressions={}".format(len(exprs) if exprs else "n/a"))
        for expr in exprs or []:
            log("    {} {}".format(expr.get_class().get_name(), expr.get_name()))
            if hasattr(expr, "texture"):
                try:
                    log("      texture={}".format(expr.get_editor_property("texture")))
                except Exception:
                    pass
    except Exception as exc:
        log("  expr_err={}".format(exc))

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
