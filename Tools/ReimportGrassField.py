import os
import unreal

PROJECT = r"C:\Users\Brandon\Desktop\Hold the Line"
SRC = os.path.join(PROJECT, "SourceArt", "Terrain")
DEST = "/Game/HoldTheLine/Terrain"

GRASS_MATERIALS = [
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/M_Material_Grass_1.M_Material_Grass_1",
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/MI_Grass_12.MI_Grass_12",
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/MI_Grass_20.MI_Grass_20",
    "/Game/Jayant_Chakradhari_Assets/Free_Grass/Materials/Grass/MI_Grass_23.MI_Grass_23",
]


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


def make_grass_two_sided():
    for path in GRASS_MATERIALS:
        material = unreal.EditorAssetLibrary.load_asset(path)
        if not material:
            unreal.log_warning("Missing grass material " + path)
            continue
        try:
            material.set_editor_property("two_sided", True)
        except Exception as exc:
            unreal.log_warning("two_sided failed {} {}".format(path, exc))
        if isinstance(material, unreal.Material):
            unreal.MaterialEditingLibrary.recompile_material(material)
        unreal.EditorAssetLibrary.save_asset(path)
        unreal.log("Grass material two-sided " + path)


def main():
    import_texture("T_MassachusettsAlbedo.png", "T_MassachusettsAlbedo", True, False)
    import_texture("T_MassachusettsNormal.png", "T_MassachusettsNormal", False, True)
    make_grass_two_sided()
    unreal.log("Reimported grass field ground")


if __name__ == "__main__":
    main()
