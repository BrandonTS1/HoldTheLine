import unreal

mat = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/M_HTL_Grass.M_HTL_Grass")
lines = []
for name in [
    "use_material_attributes",
    "bUseMaterialAttributes",
    "material_attributes",
]:
    try:
        lines.append("MAT {} = {}".format(name, mat.get_editor_property(name)))
    except Exception as exc:
        lines.append("MAT {} FAIL {}".format(name, exc))

expr = unreal.MaterialEditingLibrary.create_material_expression(
    mat, unreal.MaterialExpressionMakeMaterialAttributes, 1400, 200
)
lines.append("MAKE " + ",".join(unreal.MaterialEditingLibrary.get_material_expression_input_names(expr)))

# Try connecting the existing wind multiply into WPO on the attributes node.
wind = None
best_x = -99999
count = unreal.MaterialEditingLibrary.get_num_material_expressions(mat)
lines.append("EXPR_COUNT {}".format(count))

path = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_wpo_probe.txt"
with open(path, "w", encoding="utf-8") as out:
    out.write("\n".join(lines) + "\n")
for line in lines:
    unreal.log(line)
