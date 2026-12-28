import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\field_gun_material_inspect.txt"
PATHS = [
    "/Game/HoldTheLine/Units/FieldGun/SM_FieldGun.SM_FieldGun",
    "/Game/HoldTheLine/Units/FieldGun/field_gun_material_0.field_gun_material_0",
    "/Game/HoldTheLine/Units/FieldGun/field_gun_texture_0.field_gun_texture_0",
    "/Game/HoldTheLine/Units/FieldGun/field_gun_texture_1.field_gun_texture_1",
    "/Game/HoldTheLine/Buildings/ArtilleryPark/artillery_park_material_0.artillery_park_material_0",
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
    for prop in [
        "blend_mode",
        "shading_model",
        "two_sided",
        "used_with_skeletal_mesh",
        "used_with_nanite",
        "material_domain",
        "srgb",
        "compression_settings",
        "lod_group",
    ]:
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
        mats = asset.static_materials
        for i, mat in enumerate(mats):
            log("  static_mat[{}]={}".format(i, mat.material_interface))
    except Exception:
        pass
    try:
        exprs = unreal.MaterialEditingLibrary.get_material_expressions(asset) if asset.get_class().get_name() == "Material" else []
        log("  expressions={}".format(len(exprs)))
        for expr in exprs:
            log("    {} {}".format(expr.get_class().get_name(), expr.get_name()))
            for tex_prop in ["texture"]:
                try:
                    tex = expr.get_editor_property(tex_prop)
                    if tex:
                        log("      texture={}".format(tex.get_path_name()))
                except Exception:
                    pass
    except Exception as exc:
        log("  expr_err={}".format(exc))

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
