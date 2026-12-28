import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\field_gun_mic_inspect.txt"
PATH = "/Game/HoldTheLine/Units/FieldGun/field_gun_material_0.field_gun_material_0"
lines = []

def log(msg):
    lines.append(str(msg))
    unreal.log(str(msg))

mat = unreal.EditorAssetLibrary.load_asset(PATH)
log("MAT {} class={}".format(PATH, mat.get_class().get_name() if mat else "None"))
if mat:
    try:
        parent = mat.get_editor_property("parent")
        log("parent={}".format(parent.get_path_name() if parent else None))
    except Exception as exc:
        log("parent_err={}".format(exc))
    try:
        tex_params = mat.get_editor_property("texture_parameter_values")
        log("texture_params={}".format(len(tex_params)))
        for item in tex_params:
            info = item.get_editor_property("parameter_info")
            value = item.get_editor_property("parameter_value")
            log("  tex {} = {}".format(info.get_editor_property("name"), value.get_path_name() if value else None))
    except Exception as exc:
        log("tex_err={}".format(exc))
    try:
        scalar_params = mat.get_editor_property("scalar_parameter_values")
        for item in scalar_params:
            info = item.get_editor_property("parameter_info")
            value = item.get_editor_property("parameter_value")
            log("  scalar {} = {}".format(info.get_editor_property("name"), value))
    except Exception as exc:
        log("scalar_err={}".format(exc))
    try:
        vector_params = mat.get_editor_property("vector_parameter_values")
        for item in vector_params:
            info = item.get_editor_property("parameter_info")
            value = item.get_editor_property("parameter_value")
            log("  vector {} = {}".format(info.get_editor_property("name"), value))
    except Exception as exc:
        log("vector_err={}".format(exc))

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
