import os
import unreal

ROOT = r"C:\Users\Brandon\Desktop\Hold the Line"
MUSKET_DIR = os.path.join(ROOT, r"SourceArt\Units\Muskets")
MANIFEST = os.path.join(ROOT, r"SourceArt\musket_import_manifest.txt")

UNITS = [
    {
        "name": "ContinentalRegular",
        "folder": "/Game/HoldTheLine/Units/ContinentalRegular",
        "obj": "SM_ContinentalRegular_Musket.obj",
        "mask": "T_ContinentalRegular_MusketMask.png",
        "base": "/Game/HoldTheLine/Units/ContinentalRegular/Material_0_baseColor.Material_0_baseColor",
        "normal": "/Game/HoldTheLine/Units/ContinentalRegular/Material_0_normal.Material_0_normal",
        "mesh": "/Game/HoldTheLine/Units/ContinentalRegular/SK_ContinentalRegular.SK_ContinentalRegular",
    },
    {
        "name": "BritishLineInfantry",
        "folder": "/Game/HoldTheLine/Units/BritishLineInfantry",
        "obj": "SM_BritishLineInfantry_Musket.obj",
        "mask": "T_BritishLineInfantry_MusketMask.png",
        "base": "/Game/HoldTheLine/Units/BritishLineInfantry/Material_0_baseColor.Material_0_baseColor",
        "normal": "/Game/HoldTheLine/Units/BritishLineInfantry/Material_0_normal.Material_0_normal",
        "mesh": "/Game/HoldTheLine/Units/BritishLineInfantry/SK_BritishLineInfantry.SK_BritishLineInfantry",
    },
]


def import_file(src, dest_path, dest_name):
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = dest_path
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in task.imported_object_paths]


def create_masked_material(unit, mask_asset, lines):
    dest = "{}/M_{}_Combat".format(unit["folder"], unit["name"])
    if unreal.EditorAssetLibrary.does_asset_exist(dest):
        unreal.EditorAssetLibrary.delete_asset(dest)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_{}_Combat".format(unit["name"]),
        unit["folder"],
        unreal.Material,
        unreal.MaterialFactoryNew(),
    )
    if not material:
        lines.append("FAILED material " + dest)
        return None

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_skeletal_mesh", True)
    material.set_editor_property("opacity_mask_clip_value", 0.33)

    base_tex = unreal.EditorAssetLibrary.load_asset(unit["base"])
    normal_tex = unreal.EditorAssetLibrary.load_asset(unit["normal"])
    mask_tex = unreal.EditorAssetLibrary.load_asset(mask_asset)

    base_sample = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionTextureSample, -420, -80)
    if base_tex:
        base_sample.set_editor_property("texture", base_tex)
    unreal.MaterialEditingLibrary.connect_material_property(base_sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    if normal_tex:
        normal_sample = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionTextureSample, -420, 140)
        normal_sample.set_editor_property("texture", normal_tex)
        try:
            normal_sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        except Exception:
            pass
        unreal.MaterialEditingLibrary.connect_material_property(normal_sample, "RGB", unreal.MaterialProperty.MP_NORMAL)

    mask_sample = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionTextureSample, -420, 360)
    if mask_tex:
        mask_sample.set_editor_property("texture", mask_tex)
        mask_sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    one_minus = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionOneMinus, -160, 360)
    unreal.MaterialEditingLibrary.connect_material_expressions(mask_sample, "R", one_minus, "")
    unreal.MaterialEditingLibrary.connect_material_property(one_minus, "", unreal.MaterialProperty.MP_OPACITY_MASK)

    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(dest)
    lines.append("MATERIAL " + dest)
    return dest + ".M_{}_Combat".format(unit["name"])


def create_musket_material(unit, lines):
    dest = "{}/M_{}_Musket".format(unit["folder"], unit["name"])
    if unreal.EditorAssetLibrary.does_asset_exist(dest):
        unreal.EditorAssetLibrary.delete_asset(dest)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_{}_Musket".format(unit["name"]),
        unit["folder"],
        unreal.Material,
        unreal.MaterialFactoryNew(),
    )
    material.set_editor_property("two_sided", True)
    base_tex = unreal.EditorAssetLibrary.load_asset(unit["base"])
    sample = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionTextureSample, -360, 0)
    if base_tex:
        sample.set_editor_property("texture", base_tex)
    unreal.MaterialEditingLibrary.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(dest)
    lines.append("MUSKETMAT " + dest)
    return dest


def create_smoke_material(lines):
    folder = "/Game/HoldTheLine/FX"
    dest = folder + "/M_MusketSmoke"
    if not unreal.EditorAssetLibrary.does_directory_exist(folder):
        unreal.EditorAssetLibrary.make_directory(folder)
    if unreal.EditorAssetLibrary.does_asset_exist(dest):
        unreal.EditorAssetLibrary.delete_asset(dest)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_MusketSmoke",
        folder,
        unreal.Material,
        unreal.MaterialFactoryNew(),
    )
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    color = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -360, -40)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.62, 0.62, 0.58, 1.0))
    opacity = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -360, 140)
    opacity.set_editor_property("parameter_name", "Opacity")
    opacity.set_editor_property("default_value", 0.38)
    unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    unreal.MaterialEditingLibrary.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(dest)
    lines.append("SMOKE " + dest)


def create_worker_material(lines):
    folder = "/Game/HoldTheLine/Units/Muskets"
    dest = folder + "/M_WorkerMusket"
    if not unreal.EditorAssetLibrary.does_directory_exist(folder):
        unreal.EditorAssetLibrary.make_directory(folder)
    if unreal.EditorAssetLibrary.does_asset_exist(dest):
        unreal.EditorAssetLibrary.delete_asset(dest)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_WorkerMusket",
        folder,
        unreal.Material,
        unreal.MaterialFactoryNew(),
    )
    color = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -280, 0)
    color.set_editor_property("constant", unreal.LinearColor(0.28, 0.16, 0.08, 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_asset(dest)
    lines.append("WORKERMAT " + dest)


lines = []
asset_lib = unreal.EditorAssetLibrary

for unit in UNITS:
    obj_src = os.path.join(MUSKET_DIR, unit["obj"])
    mask_src = os.path.join(MUSKET_DIR, unit["mask"])
    musket_name = "SM_{}_Musket".format(unit["name"])
    mask_name = "T_{}_MusketMask".format(unit["name"])
    lines.append("IMPORT OBJ {} => {}".format(obj_src, import_file(obj_src, unit["folder"], musket_name)))
    lines.append("IMPORT MASK {} => {}".format(mask_src, import_file(mask_src, unit["folder"], mask_name)))
    mask_tex = asset_lib.load_asset("{}/{}.{}".format(unit["folder"], mask_name, mask_name))
    if mask_tex:
        mask_tex.set_editor_property("srgb", True)
        try:
            mask_tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        except Exception as exc:
            lines.append("MASK COMPRESS {}".format(exc))
        asset_lib.save_asset("{}/{}.{}".format(unit["folder"], mask_name, mask_name))

    musket_path = "{}/{}.{}".format(unit["folder"], musket_name, musket_name)
    mask_path = "{}/{}.{}".format(unit["folder"], mask_name, mask_name)
    musket = asset_lib.load_asset(musket_path)
    if musket:
        bounds = musket.get_bounds()
        lines.append("BOUNDS {} origin={} extent={}".format(musket_name, bounds.origin, bounds.box_extent))
        mat_path = create_musket_material(unit, lines)
        mat = asset_lib.load_asset(mat_path + ".M_{}_Musket".format(unit["name"]))
        if mat:
            musket.set_material(0, mat)
            asset_lib.save_asset(musket_path)
    else:
        lines.append("MISSING MUSKET " + musket_path)

    masked = create_masked_material(unit, mask_path, lines)
    if masked:
        lines.append("MASKED READY " + masked)

worker_obj = os.path.join(MUSKET_DIR, "SM_WorkerMusket.obj")
lines.append("IMPORT WORKER {} => {}".format(worker_obj, import_file(worker_obj, "/Game/HoldTheLine/Units/Muskets", "SM_WorkerMusket")))
create_worker_material(lines)
worker = asset_lib.load_asset("/Game/HoldTheLine/Units/Muskets/SM_WorkerMusket.SM_WorkerMusket")
worker_mat = asset_lib.load_asset("/Game/HoldTheLine/Units/Muskets/M_WorkerMusket.M_WorkerMusket")
if worker:
    bounds = worker.get_bounds()
    lines.append("BOUNDS SM_WorkerMusket origin={} extent={}".format(bounds.origin, bounds.box_extent))
    if worker_mat:
        worker.set_material(0, worker_mat)
        asset_lib.save_asset("/Game/HoldTheLine/Units/Muskets/SM_WorkerMusket.SM_WorkerMusket")

create_smoke_material(lines)
asset_lib.save_directory("/Game/HoldTheLine")

with open(MANIFEST, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("Hold the Line musket import complete")
