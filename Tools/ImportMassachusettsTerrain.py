import os
import unreal

PROJECT = r"C:\Users\Brandon\Desktop\Hold the Line"
SRC = os.path.join(PROJECT, "SourceArt", "Terrain")
DEST = "/Game/HoldTheLine/Terrain"
MAP_PATH = "/Game/Maps/Skirmish_LexingtonRoad"


def import_texture(filename, dest_name, srgb, normal=False):
    task = unreal.AssetImportTask()
    task.filename = filename if os.path.isabs(filename) else os.path.join(SRC, filename)
    task.destination_path = DEST
    task.destination_name = dest_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset = unreal.EditorAssetLibrary.load_asset(f"{DEST}/{dest_name}.{dest_name}")
    if asset:
        asset.set_editor_property("srgb", srgb)
        if normal:
            asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        unreal.EditorAssetLibrary.save_asset(f"{DEST}/{dest_name}.{dest_name}")
    return asset


def create_material(albedo, normal, detail, detail_normal):
    mat_path = f"{DEST}/M_MassachusettsGround"
    if unreal.EditorAssetLibrary.does_asset_exist(mat_path):
        unreal.EditorAssetLibrary.delete_asset(mat_path)
    factory = unreal.MaterialFactoryNew()
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_MassachusettsGround", DEST, unreal.Material, factory
    )
    albedo_expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTextureSampleParameter2D, -720, -80
    )
    albedo_expr.set_editor_property("parameter_name", "Albedo")
    if albedo:
        albedo_expr.set_editor_property("texture", albedo)
    normal_expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTextureSampleParameter2D, -720, 180
    )
    normal_expr.set_editor_property("parameter_name", "NormalMap")
    normal_expr.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if normal:
        normal_expr.set_editor_property("texture", normal)

    world = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionWorldPosition, -1180, 420
    )
    mask = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionComponentMask, -980, 420
    )
    mask.set_editor_property("r", True)
    mask.set_editor_property("g", True)
    mask.set_editor_property("b", False)
    mask.set_editor_property("a", False)
    unreal.MaterialEditingLibrary.connect_material_expressions(world, "", mask, "")
    tile = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant, -980, 540)
    tile.set_editor_property("r", 380.0)
    detail_uv = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionDivide, -800, 440)
    unreal.MaterialEditingLibrary.connect_material_expressions(mask, "", detail_uv, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(tile, "", detail_uv, "B")

    detail_expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTextureSampleParameter2D, -560, 400
    )
    detail_expr.set_editor_property("parameter_name", "DetailAlbedo")
    if detail:
        detail_expr.set_editor_property("texture", detail)
    unreal.MaterialEditingLibrary.connect_material_expressions(detail_uv, "", detail_expr, "UVs")

    detail_n_expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTextureSampleParameter2D, -560, 640
    )
    detail_n_expr.set_editor_property("parameter_name", "DetailNormal")
    detail_n_expr.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if detail_normal:
        detail_n_expr.set_editor_property("texture", detail_normal)
    unreal.MaterialEditingLibrary.connect_material_expressions(detail_uv, "", detail_n_expr, "UVs")

    detail_boost = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant, -560, 560)
    detail_boost.set_editor_property("r", 1.18)
    detail_scaled = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionMultiply, -320, 430)
    unreal.MaterialEditingLibrary.connect_material_expressions(detail_expr, "RGB", detail_scaled, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(detail_boost, "", detail_scaled, "B")
    one = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant, -320, 520)
    one.set_editor_property("r", 1.0)
    detail_mix = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -180, 430)
    mix_weight = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant, -320, 580)
    mix_weight.set_editor_property("r", 0.42)
    unreal.MaterialEditingLibrary.connect_material_expressions(one, "", detail_mix, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(detail_scaled, "", detail_mix, "B")
    unreal.MaterialEditingLibrary.connect_material_expressions(mix_weight, "", detail_mix, "Alpha")
    color = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionMultiply, -80, 40)
    unreal.MaterialEditingLibrary.connect_material_expressions(albedo_expr, "RGB", color, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(detail_mix, "", color, "B")

    n_lerp = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -80, 240)
    n_weight = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant, -320, 300)
    n_weight.set_editor_property("r", 0.55)
    unreal.MaterialEditingLibrary.connect_material_expressions(normal_expr, "RGB", n_lerp, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(detail_n_expr, "RGB", n_lerp, "B")
    unreal.MaterialEditingLibrary.connect_material_expressions(n_weight, "", n_lerp, "Alpha")

    rough = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant, -80, 480)
    rough.set_editor_property("r", 0.88)
    spec = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant, -80, 560)
    spec.set_editor_property("r", 0.12)
    unreal.MaterialEditingLibrary.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    unreal.MaterialEditingLibrary.connect_material_property(n_lerp, "", unreal.MaterialProperty.MP_NORMAL)
    unreal.MaterialEditingLibrary.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    unreal.MaterialEditingLibrary.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)
    unreal.MaterialEditingLibrary.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(mat_path)
    return mat


def create_wall_material():
    wall_diff = os.path.join(SRC, "Textures", "rock_wall_02_diff_2k.jpg")
    wall_nor = os.path.join(SRC, "Textures", "rock_wall_02_nor_gl_2k.jpg")
    diff_task = unreal.AssetImportTask()
    diff_task.filename = wall_diff
    diff_task.destination_path = DEST
    diff_task.destination_name = "T_StoneWall"
    diff_task.replace_existing = True
    diff_task.automated = True
    diff_task.save = True
    nor_task = unreal.AssetImportTask()
    nor_task.filename = wall_nor
    nor_task.destination_path = DEST
    nor_task.destination_name = "T_StoneWallNormal"
    nor_task.replace_existing = True
    nor_task.automated = True
    nor_task.save = True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([diff_task, nor_task])
    diff = unreal.EditorAssetLibrary.load_asset(f"{DEST}/T_StoneWall.T_StoneWall")
    nor = unreal.EditorAssetLibrary.load_asset(f"{DEST}/T_StoneWallNormal.T_StoneWallNormal")
    if nor:
        nor.set_editor_property("srgb", False)
        nor.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        unreal.EditorAssetLibrary.save_asset(f"{DEST}/T_StoneWallNormal.T_StoneWallNormal")

    mat_path = f"{DEST}/M_StoneWall"
    if unreal.EditorAssetLibrary.does_asset_exist(mat_path):
        unreal.EditorAssetLibrary.delete_asset(mat_path)
    factory = unreal.MaterialFactoryNew()
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_StoneWall", DEST, unreal.Material, factory)
    albedo_expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTextureSample, -380, -20
    )
    if diff:
        albedo_expr.set_editor_property("texture", diff)
    normal_expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionTextureSample, -380, 220
    )
    normal_expr.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if nor:
        normal_expr.set_editor_property("texture", nor)
    unreal.MaterialEditingLibrary.connect_material_property(albedo_expr, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    unreal.MaterialEditingLibrary.connect_material_property(normal_expr, "RGB", unreal.MaterialProperty.MP_NORMAL)
    unreal.MaterialEditingLibrary.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(mat_path)
    return mat


def hide_old_ground():
    unreal.EditorLevelLibrary.load_level(MAP_PATH)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in actor_sub.get_all_level_actors():
        label = actor.get_actor_label()
        tags = [str(t) for t in actor.tags]
        if label == "SkirmishGround" or "SkirmishGround" in tags:
            actor.set_actor_hidden_in_game(True)
            actor.set_is_temporarily_hidden_in_editor(True)
            actor.set_actor_enable_collision(False)
            unreal.log("Hid old SkirmishGround plane")
    unreal.EditorLevelLibrary.save_current_level()


def main():
    unreal.EditorAssetLibrary.make_directory(DEST)
    albedo = import_texture("T_MassachusettsAlbedo.png", "T_MassachusettsAlbedo", True, False)
    normal = import_texture("T_MassachusettsNormal.png", "T_MassachusettsNormal", False, True)
    detail = import_texture(os.path.join("Textures", "grass_ground_diff_2k.jpg"), "T_GroundDetail", True, False)
    detail_normal = import_texture(os.path.join("Textures", "grass_ground_nor_gl_2k.jpg"), "T_GroundDetailNormal", False, True)
    create_material(albedo, normal, detail, detail_normal)
    create_wall_material()
    hide_old_ground()
    unreal.log("Imported Massachusetts terrain assets")


if __name__ == "__main__":
    main()
