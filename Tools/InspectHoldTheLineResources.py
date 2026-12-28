import unreal

MANIFEST = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\resource_inspect_manifest.txt"
PATHS = [
    "/Game/HoldTheLine/Resources/Trees/SM_TreeOak.SM_TreeOak",
    "/Game/HoldTheLine/Resources/Trees/SM_TreeDefault.SM_TreeDefault",
    "/Game/HoldTheLine/Resources/Food/SM_WheatCrop.SM_WheatCrop",
    "/Game/HoldTheLine/Resources/Food/SM_CornCrop.SM_CornCrop",
    "/Game/HoldTheLine/Resources/Powder/SM_PowderBarrel.SM_PowderBarrel",
    "/Game/HoldTheLine/Resources/Powder/SM_PowderCrate.SM_PowderCrate",
    "/Game/HoldTheLine/Buildings/ContinentalHeadquarters/SM_ContinentalHeadquarters.SM_ContinentalHeadquarters",
]

lines = []
for path in PATHS:
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    if not mesh:
        lines.append("MISSING " + path)
        continue
    nanite = mesh.get_editor_property("nanite_settings")
    enabled = nanite.get_editor_property("enabled") if nanite else None
    mats = []
    for i, slot in enumerate(mesh.static_materials):
        mat = slot.material_interface
        mats.append("{}:{}".format(i, mat.get_path_name() if mat else "None"))
    bounds = mesh.get_bounds()
    lines.append("MESH {} nanite={} mats={} origin={} extent={}".format(
        path, enabled, mats, bounds.origin, bounds.box_extent))

with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line resource inspect complete")
