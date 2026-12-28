import unreal

MAT = "/Game/HoldTheLine/Grass/M_HTL_Grass.M_HTL_Grass"
mat = unreal.EditorAssetLibrary.load_asset(MAT)
lines = []
if not mat:
    raise RuntimeError("missing M_HTL_Grass")

for name in ["SM_HTL_Grass_A", "SM_HTL_Grass_B", "SM_HTL_Grass_C", "SM_HTL_Grass_D"]:
    path = "/Game/HoldTheLine/Grass/{0}.{0}".format(name)
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    if not mesh:
        lines.append("MISSING " + name)
        continue
    mesh.set_material(0, mat)
    unreal.EditorAssetLibrary.save_asset(path)
    lines.append("RESTORED " + name)

path = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\grass_restore_report.txt"
with open(path, "w", encoding="utf-8") as out:
    out.write("\n".join(lines) + "\n")
for line in lines:
    unreal.log(line)
