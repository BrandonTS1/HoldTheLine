import unreal

DEST = "/Game/HoldTheLine/Grass"
MAT_PATH = DEST + "/M_HTL_GrassDebug"
lines = []

if unreal.EditorAssetLibrary.does_asset_exist(MAT_PATH):
    unreal.EditorAssetLibrary.delete_asset(MAT_PATH)

factory = unreal.MaterialFactoryNew()
debug = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    "M_HTL_GrassDebug", DEST, unreal.Material, factory
)
debug.set_editor_property("two_sided", True)
debug.set_editor_property("use_material_attributes", True)
try:
    debug.set_editor_property("used_with_instanced_static_meshes", True)
except Exception as exc:
    lines.append("INSTANCED_ERR {}".format(exc))
try:
    debug.set_editor_property("always_evaluate_world_position_offset", True)
except Exception as exc:
    lines.append("ALWAYS_ERR {}".format(exc))
try:
    debug.set_editor_property("max_world_position_offset_displacement", 400.0)
except Exception as exc:
    lines.append("MAX_ERR {}".format(exc))

color = unreal.MaterialEditingLibrary.create_material_expression(
    debug, unreal.MaterialExpressionConstant3Vector, -200, 0
)
color.set_editor_property("constant", unreal.LinearColor(0.85, 0.08, 0.05, 1.0))
offset = unreal.MaterialEditingLibrary.create_material_expression(
    debug, unreal.MaterialExpressionConstant3Vector, -200, 160
)
offset.set_editor_property("constant", unreal.LinearColor(280.0, 0.0, 0.0, 1.0))
attrs = unreal.MaterialEditingLibrary.create_material_expression(
    debug, unreal.MaterialExpressionMakeMaterialAttributes, 200, 0
)
lines.append("BASE {}".format(unreal.MaterialEditingLibrary.connect_material_expressions(color, "", attrs, "BaseColor")))
lines.append("EMISSIVE {}".format(unreal.MaterialEditingLibrary.connect_material_expressions(color, "", attrs, "EmissiveColor")))
lines.append("WPO {}".format(unreal.MaterialEditingLibrary.connect_material_expressions(offset, "", attrs, "WorldPositionOffset")))
ok = unreal.MaterialEditingLibrary.connect_material_property(
    attrs, "", unreal.MaterialProperty.MP_FRONT_MATERIAL
)
lines.append("DEBUG_CONNECT {}".format(ok))
unreal.MaterialEditingLibrary.recompile_material(debug)
unreal.EditorAssetLibrary.save_asset(MAT_PATH)

try:
    stats = unreal.MaterialEditingLibrary.get_statistics(debug)
    lines.append("STATS vertex={} pixel={}".format(stats.num_vertex_shader_instructions, stats.num_pixel_shader_instructions))
except Exception as exc:
    lines.append("STATS_ERR {}".format(exc))

for name in ["SM_HTL_Grass_A", "SM_HTL_Grass_B", "SM_HTL_Grass_C", "SM_HTL_Grass_D"]:
    mesh = unreal.EditorAssetLibrary.load_asset("{0}/{1}.{1}".format(DEST, name))
    if mesh:
        mesh.set_material(0, debug)
        unreal.EditorAssetLibrary.save_asset("{0}/{1}.{1}".format(DEST, name))
        lines.append("ASSIGN " + name)

path = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_wpo_debug.txt"
with open(path, "w", encoding="utf-8") as out:
    out.write("\n".join(lines) + "\n")
for line in lines:
    unreal.log(line)
