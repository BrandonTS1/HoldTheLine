import unreal

MAP_PATH = "/Game/Maps/Skirmish_LexingtonRoad"

editor_asset_lib = unreal.EditorAssetLibrary
level_lib = unreal.EditorLevelLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if editor_asset_lib.does_asset_exist(MAP_PATH):
    level_lib.load_level(MAP_PATH)
else:
    level_lib.new_level(MAP_PATH)

actors = actor_sub.get_all_level_actors()

def find_by_class(class_name):
    return [a for a in actors if a.get_class().get_name() == class_name]

def find_by_label(label):
    for actor in actors:
        if actor.get_actor_label() == label:
            return actor
    return None

suns = find_by_class("DirectionalLight")
if not suns:
    sun = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0.0, 0.0, 2000.0), unreal.Rotator(-50.0, 35.0, 0.0))
    suns = [sun]
for sun in suns:
    sun.set_actor_label("Sun")
    light = sun.get_component_by_class(unreal.DirectionalLightComponent)
    if light:
        light.set_mobility(unreal.ComponentMobility.MOVABLE)
        light.set_intensity(15.0)
        light.set_editor_property("atmosphere_sun_light", True)
        unreal.log("Configured sun intensity 20 movable")

if not find_by_class("PlayerStart"):
    start = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-4800.0, -4800.0, 120.0), unreal.Rotator(0.0, 45.0, 0.0))
    if start:
        start.set_actor_label("ContinentalStart")

skies = find_by_class("SkyLight")
if not skies:
    skies = [actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 400.0), unreal.Rotator())]
for sky in skies:
    comp = sky.get_component_by_class(unreal.SkyLightComponent)
    if comp:
        comp.set_mobility(unreal.ComponentMobility.MOVABLE)
        comp.set_intensity(1.5)
        comp.recapture_sky()

if not find_by_class("SkyAtmosphere"):
    actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator())

plane_mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Plane.Plane")
grid_mat = unreal.EditorAssetLibrary.load_asset("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")
ground = find_by_label("SkirmishGround")
if ground is None:
    ground = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator())
    actors = actor_sub.get_all_level_actors()
if ground:
    ground.set_actor_label("SkirmishGround")
    ground.tags = ["SkirmishGround"]
    ground.set_actor_location(unreal.Vector(0.0, 0.0, 0.0), False, False)
    mesh_comp = ground.static_mesh_component
    if plane_mesh:
        mesh_comp.set_static_mesh(plane_mesh)
        unreal.log("Ground mesh assigned: " + str(mesh_comp.static_mesh))
    else:
        unreal.log_error("Failed to load plane mesh")
    mesh_comp.set_world_scale3d(unreal.Vector(180.0, 180.0, 1.0))
    mesh_comp.set_mobility(unreal.ComponentMobility.STATIC)
    if grid_mat:
        mesh_comp.set_material(0, grid_mat)

level_lib.save_current_level()
unreal.log("Saved " + MAP_PATH)
