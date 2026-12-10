"""
NusaModif - one-click setup for the Session 2 test drive.

Run inside Unreal Editor: Tools > Execute Python Script... > pick this file.
Safe to run again: existing assets are reused and updated, not duplicated.

Creates:
  /Game/Vehicles/Test/BP_NMTestCar   (child of ANMVehiclePawn, mesh = SKM_SportsCar)
  /Game/Core/BP_NMGameMode           (child of ANMGameMode, DefaultPawn = BP_NMTestCar)
  /Game/Maps/L_TestDrive             (Basic level + PlayerStart, GameMode override)

Requires the "Vehicle" content pack (Add > Add Feature or Content Pack > Blueprint > Vehicle).
"""
import unreal

CAR_DIR, CAR_NAME = "/Game/Vehicles/Test", "BP_NMTestCar"
GM_DIR, GM_NAME = "/Game/Core", "BP_NMGameMode"
MAP_PATH = "/Game/Maps/L_TestDrive"
MAP_TEMPLATE = "/Engine/Maps/Templates/Template_Default"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
registry = unreal.AssetRegistryHelpers.get_asset_registry()


def log(msg):
    unreal.log("[NusaModif] " + msg)


def fail(msg):
    unreal.log_error("[NusaModif] " + msg)
    raise RuntimeError(msg)


def find_asset(class_name, name_contains, package="/Script/Engine"):
    """First asset of the given class whose name contains name_contains (case-insensitive)."""
    found = registry.get_assets_by_class(unreal.TopLevelAssetPath(package, class_name), True)
    needle = name_contains.lower()
    matches = [a for a in found if needle in str(a.asset_name).lower()]
    matches.sort(key=lambda a: len(str(a.asset_name)))  # prefer the shortest / most exact name
    return matches[0].get_asset() if matches else None


def get_or_create_blueprint(directory, name, parent_class):
    path = f"{directory}/{name}"
    if eal.does_asset_exist(path):
        log(f"Reusing {path}")
        return eal.load_asset(path)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    bp = asset_tools.create_asset(name, directory, unreal.Blueprint, factory)
    if not bp:
        fail(f"Could not create {path}")
    log(f"Created {path}")
    return bp


def component_templates(bp):
    """Component templates of a Blueprint, including ones inherited from C++."""
    subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    lib = unreal.SubobjectDataBlueprintFunctionLibrary
    for handle in subsystem.k2_gather_subobject_data_for_blueprint(bp):
        obj = lib.get_object(lib.get_data(handle))
        if obj:
            yield obj


# --- 1. Vehicle content pack -------------------------------------------------
body_mesh = find_asset("SkeletalMesh", "SKM_SportsCar")
if not body_mesh:
    fail("SKM_SportsCar not found. Add the Vehicle content pack first: "
         "Content Browser > Add > Add Feature or Content Pack > Blueprint > Vehicle.")
anim_bp = find_asset("AnimBlueprint", "SportsCar")
if not anim_bp:
    fail("Anim Blueprint for SportsCar not found in the Vehicle content pack.")
log(f"Body mesh: {body_mesh.get_path_name()}")
log(f"Anim BP:   {anim_bp.get_path_name()}")

# --- 2. Car Blueprint ----------------------------------------------------------
car_bp = get_or_create_blueprint(CAR_DIR, CAR_NAME, unreal.NMVehiclePawn)

mesh_set = False
for comp in component_templates(car_bp):
    if isinstance(comp, unreal.SkeletalMeshComponent):
        comp.set_editor_property("skeletal_mesh_asset", body_mesh)
        comp.set_editor_property("animation_mode", unreal.AnimationMode.ANIMATION_BLUEPRINT)
        comp.set_editor_property("anim_class", anim_bp.generated_class())
        mesh_set = True
        break
if not mesh_set:
    fail("Could not find the Mesh component on BP_NMTestCar. Set it by hand (see CLAUDE.md / chat).")

unreal.BlueprintEditorLibrary.compile_blueprint(car_bp)
eal.save_loaded_asset(car_bp)

# --- 3. Game mode Blueprint ----------------------------------------------------
gm_bp = get_or_create_blueprint(GM_DIR, GM_NAME, unreal.NMGameMode)
unreal.BlueprintEditorLibrary.compile_blueprint(gm_bp)
gm_cdo = unreal.get_default_object(gm_bp.generated_class())
gm_cdo.set_editor_property("default_pawn_class", car_bp.generated_class())
eal.save_loaded_asset(gm_bp)

# --- 4. Test map ---------------------------------------------------------------
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if eal.does_asset_exist(MAP_PATH):
    level_sub.load_level(MAP_PATH)
    log(f"Opened {MAP_PATH}")
else:
    if not level_sub.new_level_from_template(MAP_PATH, MAP_TEMPLATE):
        level_sub.new_level(MAP_PATH)
        actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 500))
        floor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, 0))
        floor.static_mesh_component.set_static_mesh(eal.load_asset("/Engine/BasicShapes/Plane"))
        floor.set_actor_scale3d(unreal.Vector(200, 200, 1))
    log(f"Created {MAP_PATH}")

# A big floor so there is room to drive; the template floor is small.
actors = actor_sub.get_all_level_actors()
if not any(a.get_actor_label() == "NM_DriveFloor" for a in actors):
    drive_floor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, -1))
    drive_floor.set_actor_label("NM_DriveFloor")
    drive_floor.static_mesh_component.set_static_mesh(eal.load_asset("/Engine/BasicShapes/Plane"))
    drive_floor.set_actor_scale3d(unreal.Vector(400, 400, 1))  # 400 m x 400 m

if not any(isinstance(a, unreal.PlayerStart) for a in actors):
    actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 120))

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", gm_bp.generated_class())
level_sub.save_current_level()

log("Done. Press Play. W/S = gas/brake, A/D = steer, Space = handbrake, C = camera, R = reset.")
log("If a red message says a wheel bone is missing, fix Wheel Setups in BP_NMTestCar.")
