import unreal

PROJECT = r"C:\Users\Brandon\Desktop\Hold the Line"
UNIT_DIR = PROJECT + r"\SourceArt\Units"
MANIFEST = PROJECT + r"\SourceArt\field_gun_parts_import_manifest.txt"
DEST_PATH = "/Game/HoldTheLine/Units/FieldGun"

PARTS = [
    ("field_gun_wheel_l.obj", "SM_FieldGunWheelL"),
    ("field_gun_wheel_r.obj", "SM_FieldGunWheelR"),
]


def log_line(lines, msg):
    lines.append(str(msg))
    unreal.log(str(msg))


def find_mesh(dest_name):
    preferred = "{}/{}.{}".format(DEST_PATH, dest_name, dest_name)
    if unreal.EditorAssetLibrary.does_asset_exist(preferred):
        return preferred
    assets = unreal.EditorAssetLibrary.list_assets(DEST_PATH, recursive=True, include_folder=False)
    for path in assets:
        loaded = unreal.EditorAssetLibrary.load_asset(path)
        if loaded and loaded.get_class().get_name() == "StaticMesh" and dest_name.lower() in path.lower():
            return path
    return ""


def import_mesh(src, dest_name):
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = DEST_PATH
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    imported = [str(p) for p in task.imported_object_paths]
    found = find_mesh(dest_name)
    if not found:
        stem = src.rsplit("\\", 1)[-1].rsplit(".", 1)[0]
        found = find_mesh(stem)
    return imported, found


def set_texture_flags(path, srgb, compression):
    tex = unreal.EditorAssetLibrary.load_asset(path)
    if not tex:
        return False
    tex.set_editor_property("srgb", srgb)
    tex.set_editor_property("compression_settings", compression)
    unreal.EditorAssetLibrary.save_asset(path)
    return True


def ensure_field_gun_material(lines):
    mat_path = DEST_PATH + "/M_FieldGun.M_FieldGun"
    albedo = unreal.EditorAssetLibrary.load_asset(DEST_PATH + "/field_gun_texture_0.field_gun_texture_0")
    normal = unreal.EditorAssetLibrary.load_asset(DEST_PATH + "/field_gun_texture_1.field_gun_texture_1")
    if not albedo or not normal:
        log_line(lines, "MATERIAL_MISSING_TEXTURES")
        return None

    set_texture_flags(DEST_PATH + "/field_gun_texture_0.field_gun_texture_0", True, unreal.TextureCompressionSettings.TC_DEFAULT)
    set_texture_flags(DEST_PATH + "/field_gun_texture_1.field_gun_texture_1", False, unreal.TextureCompressionSettings.TC_NORMALMAP)

    if unreal.EditorAssetLibrary.does_asset_exist(mat_path):
        material = unreal.EditorAssetLibrary.load_asset(mat_path)
    else:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "M_FieldGun", DEST_PATH, unreal.Material, unreal.MaterialFactoryNew()
        )

    if not material:
        log_line(lines, "MATERIAL_CREATE_FAILED")
        return None

    mel = unreal.MaterialEditingLibrary
    try:
        mel.delete_all_material_expressions(material)
    except Exception as exc:
        log_line(lines, "CLEAR_EXPR_ERR {}".format(exc))

    base = mel.create_material_expression(material, unreal.MaterialExpressionTextureSample, -480, -80)
    base.set_editor_property("texture", albedo)
    try:
        base.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    except Exception:
        pass
    mel.connect_material_property(base, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    nrm = mel.create_material_expression(material, unreal.MaterialExpressionTextureSample, -480, 160)
    nrm.set_editor_property("texture", normal)
    try:
        nrm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    except Exception:
        pass
    mel.connect_material_property(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL)

    rough = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -480, 360)
    rough.set_editor_property("r", 0.72)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    metal = mel.create_material_expression(material, unreal.MaterialExpressionConstant, -480, 460)
    metal.set_editor_property("r", 0.08)
    mel.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)

    material.set_editor_property("two_sided", True)
    try:
        material.set_editor_property("used_with_nanite", True)
    except Exception:
        pass
    mel.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(mat_path)
    log_line(lines, "MATERIAL {}".format(mat_path))
    return material


def assign_material(mesh_path, material, lines):
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    if not mesh or not material:
        return
    try:
        mesh.set_material(0, material)
    except Exception as exc:
        log_line(lines, "SET_MAT_ERR {} {}".format(mesh_path, exc))
    unreal.EditorAssetLibrary.save_asset(mesh_path)
    log_line(lines, "ASSIGNED {} -> {}".format(mesh_path, material.get_path_name()))


lines = []
for filename, dest_name in PARTS:
    src = UNIT_DIR + "\\" + filename
    imported, found = import_mesh(src, dest_name)
    log_line(lines, "IMPORTED {} -> {}".format(src, imported))
    log_line(lines, "FOUND {}".format(found))
    if found:
        mesh = unreal.EditorAssetLibrary.load_asset(found)
        if mesh:
            bounds = mesh.get_bounds()
            log_line(lines, "BOUNDS {} origin={} extent={}".format(dest_name, bounds.origin, bounds.box_extent))

material = ensure_field_gun_material(lines)
for mesh_name in ["SM_FieldGun", "SM_FieldGunBody", "SM_FieldGunWheelL", "SM_FieldGunWheelR"]:
    path = "{}/{}.{}".format(DEST_PATH, mesh_name, mesh_name)
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        assign_material(path, material, lines)
    else:
        log_line(lines, "MISSING_MESH {}".format(path))

with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
