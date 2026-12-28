import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\free_grass_material_inspect.txt"
lines = []

def log(msg):
    lines.append(str(msg))
    unreal.log(str(msg))

def dump_textures(asset, label):
    log(f"{label} {asset.get_path_name() if asset else None}")
    if not asset:
        return
    try:
        values = asset.get_editor_property("texture_parameter_values")
        log(f"  texture_parameter_values={len(values)}")
        for value in values:
            info = value.get_editor_property("parameter_info")
            tex = value.get_editor_property("parameter_value")
            log(f"  tex {info.get_editor_property('name')} = {tex}")
    except Exception as exc:
        log(f"  texture_parameter_values_err={exc}")
    try:
        names = unreal.MaterialEditingLibrary.get_texture_parameter_names(asset)
        log(f"  editing_names={list(names)}")
        for name in names:
            tex = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(asset, name)
            log(f"  editing {name} = {tex}")
    except Exception as exc:
        log(f"  editing_err={exc}")

parent = unreal.EditorAssetLibrary.load_asset("/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/M_Material_Grass_1.M_Material_Grass_1")
dump_textures(parent, "PARENT")
try:
    names = unreal.MaterialEditingLibrary.get_texture_parameter_names(parent)
    log(f"PARENT names={list(names)}")
    for name in names:
        tex = unreal.MaterialEditingLibrary.get_material_default_texture_parameter_value(parent, name)
        log(f"PARENT default {name} = {tex}")
except Exception as exc:
    log(f"PARENT names_err={exc}")

for name in ["MI_Grass_12", "MI_Grass_20", "MI_Grass_23"]:
    mi = unreal.EditorAssetLibrary.load_asset(f"/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/{name}.{name}")
    dump_textures(mi, name)

for name in ["T_Grass_12", "T_Grass_20", "T_Grass_23"]:
    tex = unreal.EditorAssetLibrary.load_asset(f"/Game/Jayant_Chakradhari_Assets/Free_Grass/Textures/Grass/{name}.{name}")
    log(f"LOCAL {name} loaded={bool(tex)}")

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines))
