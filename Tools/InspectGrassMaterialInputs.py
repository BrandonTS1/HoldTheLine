import unreal

mat = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/M_HTL_Grass.M_HTL_Grass")
lines = []
lines.append("USE_ATTR {}".format(mat.get_editor_property("use_material_attributes")))
lines.append("TWO_SIDED {}".format(mat.get_editor_property("two_sided")))
for name in dir(unreal.MaterialProperty):
    if name.startswith("MP_"):
        prop = getattr(unreal.MaterialProperty, name)
        try:
            node = unreal.MaterialEditingLibrary.get_material_property_input_node(mat, prop)
            lines.append("INPUT {} {}".format(name, node.get_class().get_name() if node else "none"))
        except Exception as exc:
            lines.append("INPUT {} FAIL {}".format(name, exc))

try:
    stats = unreal.MaterialEditingLibrary.get_statistics(mat)
    lines.append("STATS {}".format(stats))
except Exception as exc:
    lines.append("STATS_FAIL {}".format(exc))

path = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_material_inputs.txt"
with open(path, "w", encoding="utf-8") as out:
    out.write("\n".join(lines) + "\n")
for line in lines:
    unreal.log(line)
