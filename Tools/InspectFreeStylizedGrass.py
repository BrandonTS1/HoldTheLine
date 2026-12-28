import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\free_stylized_grass_inspect.txt"
lines = []

def log(msg):
    lines.append(str(msg))
    unreal.log(str(msg))

def inspect_mesh(path):
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    log(f"MESH {path} loaded={bool(mesh)}")
    if not mesh:
        return
    bounds = mesh.get_bounds()
    log(f"  origin={bounds.origin} extent={bounds.box_extent}")
    try:
        log(f"  nanite={mesh.get_editor_property('nanite_settings').enabled}")
    except Exception as exc:
        log(f"  nanite_err={exc}")
    try:
        log(f"  lods={mesh.get_num_lods()} tris0={mesh.get_num_triangles(0)} verts0={mesh.get_num_vertices(0)}")
    except Exception as exc:
        log(f"  lod_err={exc}")
    try:
        mats = mesh.static_materials
        for i, mat in enumerate(mats):
            log(f"  mat[{i}]={mat.material_interface}")
    except Exception as exc:
        log(f"  mat_err={exc}")

for name in ["SM_Grass_12", "SM_Grass_20", "SM_Grass_23"]:
    inspect_mesh(f"/Game/Jayant_Chakradhari_Assets/Free_Grass/Textured_Meshes/Grass_Meshes/{name}.{name}")

for name in ["SM_Grass_01", "SM_Grass_04", "SM_Grass_08"]:
    inspect_mesh(f"/Game/Light_Foliage/Meshes/{name}.{name}")

for path in [
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/M_Material_Grass_1.M_Material_Grass_1",
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/MI_Grass_12.MI_Grass_12",
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/MI_Grass_20.MI_Grass_20",
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/MI_Grass_23.MI_Grass_23",
]:
    asset = unreal.EditorAssetLibrary.load_asset(path)
    log(f"MAT {path} loaded={bool(asset)} class={asset.get_class().get_name() if asset else None}")
    if asset:
        try:
            log(f"  blend={asset.get_editor_property('blend_mode')} two_sided={asset.get_editor_property('two_sided')}")
        except Exception as exc:
            try:
                parent = asset.get_editor_property("parent")
                log(f"  parent={parent}")
                if parent:
                    log(f"  parent_blend={parent.get_editor_property('blend_mode')} parent_two_sided={parent.get_editor_property('two_sided')}")
            except Exception as inner:
                log(f"  mat_prop_err={exc} / {inner}")

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines))
