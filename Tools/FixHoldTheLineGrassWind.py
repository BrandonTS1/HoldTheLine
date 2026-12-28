import unreal

MAT_PATH = "/Game/HoldTheLine/Grass/M_HTL_Grass.M_HTL_Grass"
MESHES = [
    "SM_HTL_Grass_A",
    "SM_HTL_Grass_B",
    "SM_HTL_Grass_C",
    "SM_HTL_Grass_D",
]

lines = []
mat = unreal.EditorAssetLibrary.load_asset(MAT_PATH)
data = mat.get_editor_property("editor_only_data")
lines.append("DATA_DIR " + ",".join(sorted(dir(data))))

offset = None
best_x = -99999
for expr in mat.get_editor_property("expressions"):
    if not expr or expr.get_class().get_name() != "MaterialExpressionMultiply":
        continue
    try:
        x = int(expr.get_editor_property("material_expression_editor_x"))
    except Exception:
        x = 0
    lines.append("MUL x={}".format(x))
    if x >= best_x:
        best_x = x
        offset = expr
lines.append("OFFSET_X {}".format(best_x))

connected = False
for prop_value in (11, "MP_WorldPositionOffset", "WorldPositionOffset"):
    try:
        ok = unreal.MaterialEditingLibrary.connect_material_property(offset, "", prop_value)
        lines.append("CONNECT {} -> {}".format(prop_value, ok))
        if ok:
            connected = True
            break
    except Exception as exc:
        lines.append("CONNECT_FAIL {} {}".format(prop_value, exc))

if not connected:
    try:
        prop = unreal.MaterialProperty.cast(11)
        ok = unreal.MaterialEditingLibrary.connect_material_property(offset, "", prop)
        lines.append("CONNECT_CAST {}".format(ok))
        connected = bool(ok)
    except Exception as exc:
        lines.append("CONNECT_CAST_FAIL {}".format(exc))

try:
    unreal.MaterialEditingLibrary.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(MAT_PATH)
    lines.append("RECOMPILED")
except Exception as exc:
    lines.append("RECOMPILE_FAIL {}".format(exc))

for name in MESHES:
    mesh = unreal.EditorAssetLibrary.load_asset("/Game/HoldTheLine/Grass/{0}.{0}".format(name))
    if not mesh:
        lines.append("MISSING " + name)
        continue
    try:
        settings = mesh.get_editor_property("nanite_settings")
        settings.set_editor_property("enabled", False)
        mesh.set_editor_property("nanite_settings", settings)
        lines.append("NANITE_OFF " + name)
    except Exception as exc:
        lines.append("NANITE_FAIL {} {}".format(name, exc))
    unreal.EditorAssetLibrary.save_asset("/Game/HoldTheLine/Grass/{0}.{0}".format(name))

path = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_wind_fix.txt"
with open(path, "w", encoding="utf-8") as out:
    out.write("\n".join(lines) + "\n")
for line in lines:
    unreal.log(line)
