import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\unit_building_material_inspect.txt"
PATHS = [
    "/Game/HoldTheLine/Units/ContinentalRegular/Material_0.Material_0",
    "/Game/HoldTheLine/Units/BritishLineInfantry/Material_0.Material_0",
    "/Game/HoldTheLine/Units/ContinentalMilitiaman/Material_0.Material_0",
    "/Game/HoldTheLine/Units/BritishCampFollower/Material_0.Material_0",
    "/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular.SK_ContinentalRegular",
    "/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry.SK_BritishLineInfantry",
    "/Game/HoldTheLine/Units/ContinentalMilitiaman/SK_ContinentalMilitiaman.SK_ContinentalMilitiaman",
    "/Game/HoldTheLine/Units/BritishCampFollower/SK_BritishCampFollower.SK_BritishCampFollower",
    "/Game/HoldTheLine/Buildings/ContinentalHeadquarters/continental_headquarters_material_0.continental_headquarters_material_0",
    "/Game/HoldTheLine/Buildings/BritishHeadquarters/british_headquarters_material_0.british_headquarters_material_0",
    "/Game/HoldTheLine/Buildings/ContinentalHeadquarters/SM_ContinentalHeadquarters.SM_ContinentalHeadquarters",
    "/Game/HoldTheLine/Buildings/BritishHeadquarters/SM_BritishHeadquarters.SM_BritishHeadquarters",
    "/Game/DeadBodies_Poses_nikoff/Demo/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple",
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
        "used_with_static_lighting",
        "material_domain",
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
        mats = asset.get_editor_property("materials")
        for i, mat in enumerate(mats):
            log("  skel_mat[{}]={}".format(i, mat))
    except Exception:
        pass
    try:
        mats = asset.static_materials
        for i, mat in enumerate(mats):
            log("  static_mat[{}]={}".format(i, mat.material_interface))
    except Exception:
        pass
    try:
        nanite = asset.get_editor_property("nanite_settings")
        log("  nanite={}".format(nanite.enabled))
    except Exception:
        pass

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Wrote " + OUT)
