import unreal

OUT = r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\corpse_skeleton_inspect.txt"
lines = []

def log(msg):
    lines.append(str(msg))
    unreal.log(str(msg))

def bone_names(mesh):
    names = []
    try:
        skeleton = mesh.skeleton
        ref = skeleton.get_reference_skeleton() if skeleton else None
    except Exception:
        ref = None
    try:
        count = mesh.get_num_bones() if hasattr(mesh, "get_num_bones") else 0
    except Exception:
        count = 0
    if count:
        for i in range(count):
            try:
                names.append(str(mesh.get_bone_name(i)))
            except Exception:
                break
    if not names:
        try:
            names = [str(n) for n in mesh.get_editor_property("skeleton").get_editor_property("bone_tree")]
        except Exception as exc:
            log(f"  bone_err={exc}")
    return names

def inspect_skel(path):
    mesh = unreal.EditorAssetLibrary.load_asset(path)
    log(f"SKEL {path} loaded={bool(mesh)}")
    if not mesh:
        return
    try:
        log(f"  skeleton={mesh.skeleton}")
    except Exception as exc:
        log(f"  skeleton_err={exc}")
    names = bone_names(mesh)
    log(f"  bones={len(names)}")
    log("  " + ", ".join(names[:80]))
    try:
        mats = mesh.materials
        for i, mat in enumerate(mats):
            log(f"  mat[{i}]={mat.material_interface}")
    except Exception as exc:
        log(f"  mat_err={exc}")

inspect_skel("/Game/DeadBodies_Poses_nikoff/Demo/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")
inspect_skel("/Game/HoldTheLine/Units/ContinentalMilitiaman/SK_ContinentalMilitiaman.SK_ContinentalMilitiaman")
inspect_skel("/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular.SK_ContinentalRegular")
inspect_skel("/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry.SK_BritishLineInfantry")
inspect_skel("/Game/HoldTheLine/Units/BritishCampFollower/SK_BritishCampFollower.SK_BritishCampFollower")

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines))
