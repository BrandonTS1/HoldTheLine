import os
import unreal

PROJECT = r"C:\Users\Brandon\Desktop\Hold the Line"
SRC = os.path.join(PROJECT, "SourceArt", "Grass")
DEST = "/Game/HoldTheLine/Grass"
MAT_PATH = "/Game/HoldTheLine/Grass/M_HTL_Grass"

MESHES = [
    "SM_HTL_Grass_A",
    "SM_HTL_Grass_B",
    "SM_HTL_Grass_C",
    "SM_HTL_Grass_D",
]


def connect(src, src_pin, dst, dst_pin):
    ok = unreal.MaterialEditingLibrary.connect_material_expressions(src, src_pin, dst, dst_pin)
    if not ok:
        unreal.log_warning("Connect failed {} -> {}".format(src_pin, dst_pin))
    return ok


def create_material():
    if unreal.EditorAssetLibrary.does_asset_exist(MAT_PATH):
        unreal.EditorAssetLibrary.delete_asset(MAT_PATH)
    factory = unreal.MaterialFactoryNew()
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_HTL_Grass", DEST, unreal.Material, factory
    )
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    try:
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    except Exception:
        pass
    try:
        mat.set_editor_property("used_with_instanced_static_meshes", True)
    except Exception:
        pass
    try:
        mat.set_editor_property("always_evaluate_world_position_offset", True)
    except Exception:
        pass
    try:
        mat.set_editor_property("max_world_position_offset_displacement", 24.0)
    except Exception:
        pass

    local_pos = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionLocalPosition, -1180, -40
    )
    try:
        local_pos.set_editor_property("included_offsets", unreal.PositionIncludedOffsets.EXCLUDE_OFFSETS)
    except Exception as exc:
        unreal.log_warning("LocalPosition offsets {}".format(exc))
    try:
        local_pos.set_editor_property("local_origin", unreal.LocalPositionOrigin.INSTANCE)
    except Exception as exc:
        unreal.log_warning("LocalPosition origin {}".format(exc))
    local_z = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionComponentMask, -980, -40
    )
    local_z.set_editor_property("r", False)
    local_z.set_editor_property("g", False)
    local_z.set_editor_property("b", True)
    local_z.set_editor_property("a", False)
    connect(local_pos, "", local_z, "")
    height_scale = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -980, 40
    )
    height_scale.set_editor_property("r", 46.0)
    height_div = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionDivide, -780, -20
    )
    connect(local_z, "", height_div, "A")
    connect(height_scale, "", height_div, "B")
    height = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionSaturate, -640, -20
    )
    connect(height_div, "", height, "")
    unreal.log("Grass height uses local Z")

    wind_weight = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionPower, -580, -40
    )
    power = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -780, 40
    )
    power.set_editor_property("r", 1.65)
    connect(height, "", wind_weight, "Base")
    connect(power, "", wind_weight, "Exp")

    time = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTime, -980, 180
    )
    speed = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionScalarParameter, -980, 260
    )
    speed.set_editor_property("parameter_name", "Speed")
    speed.set_editor_property("default_value", 1.35)
    timed = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, -760, 200
    )
    connect(time, "", timed, "A")
    connect(speed, "", timed, "B")

    world = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionWorldPosition, -980, 360
    )
    world_xy = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionComponentMask, -780, 360
    )
    world_xy.set_editor_property("r", True)
    world_xy.set_editor_property("g", True)
    world_xy.set_editor_property("b", False)
    world_xy.set_editor_property("a", False)
    connect(world, "", world_xy, "")
    phase_scale = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -780, 450
    )
    phase_scale.set_editor_property("r", 0.011)
    phase_xy = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, -580, 380
    )
    connect(world_xy, "", phase_xy, "A")
    connect(phase_scale, "", phase_xy, "B")
    phase_x = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionComponentMask, -400, 340
    )
    phase_x.set_editor_property("r", True)
    phase_x.set_editor_property("g", False)
    phase_x.set_editor_property("b", False)
    phase_x.set_editor_property("a", False)
    connect(phase_xy, "", phase_x, "")
    phase_y = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionComponentMask, -400, 420
    )
    phase_y.set_editor_property("r", False)
    phase_y.set_editor_property("g", True)
    phase_y.set_editor_property("b", False)
    phase_y.set_editor_property("a", False)
    connect(phase_xy, "", phase_y, "")
    phase_sum = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionAdd, -220, 370
    )
    connect(phase_x, "", phase_sum, "A")
    connect(phase_y, "", phase_sum, "B")
    phase = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionAdd, -40, 250
    )
    connect(timed, "", phase, "A")
    connect(phase_sum, "", phase, "B")

    wave_a = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionSine, 140, 200
    )
    connect(phase, "", wave_a, "")
    phase_b_scale = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -40, 340
    )
    phase_b_scale.set_editor_property("r", 1.73)
    phase_b = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, 140, 320
    )
    connect(phase, "", phase_b, "A")
    connect(phase_b_scale, "", phase_b, "B")
    wave_b = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionSine, 320, 320
    )
    connect(phase_b, "", wave_b, "")
    wave_a_w = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, 140, 140
    )
    wave_a_w.set_editor_property("r", 0.68)
    wave_b_w = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, 320, 400
    )
    wave_b_w.set_editor_property("r", 0.32)
    wave_a_s = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, 320, 200
    )
    connect(wave_a, "", wave_a_s, "A")
    connect(wave_a_w, "", wave_a_s, "B")
    wave_b_s = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, 500, 320
    )
    connect(wave_b, "", wave_b_s, "A")
    connect(wave_b_w, "", wave_b_s, "B")
    wave = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionAdd, 680, 250
    )
    connect(wave_a_s, "", wave, "A")
    connect(wave_b_s, "", wave, "B")

    strength = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionScalarParameter, 500, 80
    )
    strength.set_editor_property("parameter_name", "WindStrength")
    strength.set_editor_property("default_value", 14.0)
    sway = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, 860, 180
    )
    connect(wave, "", sway, "A")
    connect(strength, "", sway, "B")
    sway_weighted = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, 1040, 140
    )
    connect(sway, "", sway_weighted, "A")
    connect(wind_weight, "", sway_weighted, "B")

    wind_dir = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionVectorParameter, 860, 280
    )
    wind_dir.set_editor_property("parameter_name", "WindDirection")
    wind_dir.set_editor_property("default_value", unreal.LinearColor(1.0, 0.38, 0.0, 1.0))
    offset = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, 1220, 200
    )
    connect(wind_dir, "", offset, "A")
    connect(sway_weighted, "", offset, "B")

    base_color = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionVectorParameter, -580, -220
    )
    base_color.set_editor_property("parameter_name", "BaseColor")
    base_color.set_editor_property("default_value", unreal.LinearColor(0.16, 0.32, 0.07, 1.0))
    tip_color = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionVectorParameter, -580, -140
    )
    tip_color.set_editor_property("parameter_name", "TipColor")
    tip_color.set_editor_property("default_value", unreal.LinearColor(0.40, 0.56, 0.16, 1.0))
    color = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionLinearInterpolate, -280, -180
    )
    connect(base_color, "", color, "A")
    connect(tip_color, "", color, "B")
    connect(height, "", color, "Alpha")

    rough = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -80, 40
    )
    rough.set_editor_property("r", 0.78)
    spec = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -80, 110
    )
    spec.set_editor_property("r", 0.12)
    emissive_scale = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -80, 180
    )
    emissive_scale.set_editor_property("r", 0.18)
    emissive = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMultiply, 80, -40
    )
    connect(color, "", emissive, "A")
    connect(emissive_scale, "", emissive, "B")

    attributes = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionMakeMaterialAttributes, 1400, 40
    )
    for pin_name, source in (
        ("BaseColor", color),
        ("Roughness", rough),
        ("Specular", spec),
        ("EmissiveColor", emissive),
        ("WorldPositionOffset", offset),
    ):
        ok = connect(source, "", attributes, pin_name)
        unreal.log("Attr pin {} -> {}".format(pin_name, ok))
    mat.set_editor_property("use_material_attributes", True)
    attributes_connected = False
    for prop_value in (
        getattr(unreal.MaterialProperty, "MP_MATERIAL_ATTRIBUTES", None),
        getattr(unreal.MaterialProperty, "MP_FRONT_MATERIAL", None),
    ):
        if prop_value is None:
            continue
        try:
            attributes_connected = bool(
                unreal.MaterialEditingLibrary.connect_material_property(attributes, "", prop_value)
            )
            unreal.log("Attributes connect {} -> {}".format(prop_value, attributes_connected))
            if attributes_connected:
                break
        except Exception as exc:
            unreal.log_warning("Attributes connect failed {} {}".format(prop_value, exc))
    if not attributes_connected:
        unreal.log_warning("Material attributes were not connected")
    unreal.MaterialEditingLibrary.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(MAT_PATH)
    return mat


def import_mesh(name):
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SRC, name + ".obj")
    task.destination_path = DEST
    task.destination_name = name
    task.replace_existing = True
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset = unreal.EditorAssetLibrary.load_asset(f"{DEST}/{name}.{name}")
    return asset


def main():
    unreal.EditorAssetLibrary.make_directory(DEST)
    mat = create_material()
    lines = []
    for name in MESHES:
        mesh = import_mesh(name)
        if not mesh:
            lines.append("MISSING " + name)
            continue
        try:
            mesh.set_material(0, mat)
        except Exception as exc:
            lines.append("MATFAIL {} {}".format(name, exc))
        try:
            settings = mesh.get_editor_property("nanite_settings")
            settings.set_editor_property("enabled", False)
            applied = False
            try:
                subsystem = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
                subsystem.set_nanite_settings(mesh, settings, True)
                applied = True
            except Exception:
                mesh.set_editor_property("nanite_settings", settings)
            try:
                mesh.build()
            except Exception:
                pass
            settings = mesh.get_editor_property("nanite_settings")
            lines.append("NANITE {} enabled={} applied={}".format(name, settings.get_editor_property("enabled"), applied))
        except Exception as exc:
            lines.append("NANITE_FAIL {} {}".format(name, exc))
        bounds = mesh.get_bounds()
        lines.append(
            "MESH {} origin=({:.2f},{:.2f},{:.2f}) extent=({:.2f},{:.2f},{:.2f})".format(
                name,
                bounds.origin.x,
                bounds.origin.y,
                bounds.origin.z,
                bounds.box_extent.x,
                bounds.box_extent.y,
                bounds.box_extent.z,
            )
        )
        unreal.EditorAssetLibrary.save_asset(f"{DEST}/{name}.{name}")
    report = os.path.join(PROJECT, "SourceArt", "grass_import_report.txt")
    with open(report, "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")
    unreal.log("Imported Hold the Line grass")
    for line in lines:
        unreal.log(line)


if __name__ == "__main__":
    main()
