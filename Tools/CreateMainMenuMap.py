import unreal

MAP_PATH = "/Game/Maps/MainMenu"
SKIRMISH_PATH = "/Game/Maps/Skirmish_LexingtonRoad"

editor_asset_lib = unreal.EditorAssetLibrary
level_lib = unreal.EditorLevelLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

def ensure_menu_map():
    if editor_asset_lib.does_asset_exist(MAP_PATH):
        level_lib.load_level(MAP_PATH)
    else:
        level_lib.new_level(MAP_PATH)

    world = unreal.EditorLevelLibrary.get_editor_world()
    if world:
        settings = world.get_world_settings()
        if settings:
            settings.set_editor_property("default_game_mode", unreal.MainMenuGameMode)

    actors = actor_sub.get_all_level_actors()
    has_start = any(a.get_class().get_name() == "PlayerStart" for a in actors)
    if not has_start:
        start = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0.0, 0.0, 120.0), unreal.Rotator())
        if start:
            start.set_actor_label("MenuStart")

    has_light = any(a.get_class().get_name() == "DirectionalLight" for a in actors)
    if not has_light:
        actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0.0, 0.0, 400.0), unreal.Rotator(-50.0, 35.0, 0.0))

    level_lib.save_current_level()
    unreal.log("Saved " + MAP_PATH)

def set_skirmish_game_mode():
    if not editor_asset_lib.does_asset_exist(SKIRMISH_PATH):
        return
    level_lib.load_level(SKIRMISH_PATH)
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world:
        settings = world.get_world_settings()
        if settings:
            settings.set_editor_property("default_game_mode", unreal.HoldTheLineGameMode)
    level_lib.save_current_level()
    unreal.log("Updated game mode on " + SKIRMISH_PATH)

ensure_menu_map()
set_skirmish_game_mode()
