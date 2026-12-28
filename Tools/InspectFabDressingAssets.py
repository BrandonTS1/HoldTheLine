import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\fab_dressing_inspect.txt"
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
        mats = mesh.static_materials
        for i, mat in enumerate(mats):
            log(f"  mat[{i}]={mat.material_interface}")
    except Exception as exc:
        log(f"  mat_err={exc}")

def inspect_skel(path):
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    log(f"SKEL {path} loaded={bool(mesh)}")
    if not mesh:
        return
    try:
        log(f"  skeleton={mesh.skeleton}")
    except Exception as exc:
        log(f"  skeleton_err={exc}")
    bounds = mesh.get_bounds()
    log(f"  origin={bounds.origin} extent={bounds.box_extent}")

def inspect_anim(path):
    anim = unreal.EditorAssetLibrary.load_asset(path)
    log(f"ANIM {path} loaded={bool(anim)}")
    if not anim:
        return
    try:
        log(f"  skeleton={anim.get_editor_property('skeleton')} length={anim.get_play_length()}")
    except Exception as exc:
        log(f"  anim_err={exc}")

inspect_mesh("/Game/HighPoly_Tree_Model/Meshes/SM_HP_Tree.SM_HP_Tree")
for name in [
    "SM_Grass_01", "SM_Grass_04", "SM_Bush_01", "SM_Bush_03", "SM_Shrub_01",
    "SM_Flowers_01", "SM_Rock_01", "SM_Rock_04"
]:
    inspect_mesh(f"/Game/Light_Foliage/Meshes/{name}.{name}")

inspect_skel("/Game/DeadBodies_Poses_nikoff/Demo/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")
inspect_skel("/Game/DeadBodies_Poses_nikoff/Demo/Mannequins/Meshes/SK_Mannequin.SK_Mannequin")
inspect_anim("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Lie_01.AS_DeadBody_Pose_Lie_01")
inspect_anim("/Game/DeadBodies_Poses_nikoff/Animations/AS_DeadBody_Pose_Sit_01.AS_DeadBody_Pose_Sit_01")

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines))
