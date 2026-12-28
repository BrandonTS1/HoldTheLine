import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\free_grass_material_fix.txt"
lines = []

def log(msg):
    lines.append(str(msg))
    unreal.log(str(msg))

parent_path = "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/M_Material_Grass_1.M_Material_Grass_1"
parent = unreal.EditorAssetLibrary.load_asset(parent_path)
if not parent:
    log("missing parent material")
else:
    parent.set_editor_property("two_sided", True)
    unreal.MaterialEditingLibrary.recompile_material(parent)
    saved = unreal.EditorAssetLibrary.save_asset(parent_path)
    log(f"parent two_sided={parent.get_editor_property('two_sided')} saved={saved}")

fixes = {
    "MI_Grass_12": "/Game/Jayant_Chakradhari_Assets/Free_Grass/Textures/Grass/T_Grass_12.T_Grass_12",
    "MI_Grass_20": "/Game/Jayant_Chakradhari_Assets/Free_Grass/Textures/Grass/T_Grass_20.T_Grass_20",
    "MI_Grass_23": "/Game/Jayant_Chakradhari_Assets/Free_Grass/Textures/Grass/T_Grass_23.T_Grass_23",
}
for name, tex_path in fixes.items():
    mi_path = f"/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/{name}.{name}"
    mi = unreal.EditorAssetLibrary.load_asset(mi_path)
    tex = unreal.EditorAssetLibrary.load_asset(tex_path)
    if not mi or not tex:
        log(f"{name} missing mi={bool(mi)} tex={bool(tex)}")
        continue
    unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mi, "Leaf Alpha Texture", tex)
    unreal.MaterialEditingLibrary.update_material_instance(mi)
    saved = unreal.EditorAssetLibrary.save_asset(mi_path)
    bound = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(mi, "Leaf Alpha Texture")
    log(f"{name} bound={bound} saved={saved}")

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines))
