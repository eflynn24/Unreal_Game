"""Create the editable Chapter One road sequence and same-level arrival route.

Run once from Unreal Editor Python. Existing hand-authored actors are preserved;
only actors with the Chapter One labels below are updated.
"""
import math
import pathlib
import unreal

MAP = "/Game/Evergreen/Maps/DesertLantern_Motel"
SEQ_PATH = "/Game/Evergreen/Narrative/Sequences/LS_ChapterOneArrival"
AS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ASSET_TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
ROOT = "/Game/Evergreen/Narrative"
PTS = [
    # A single broad S-bend from the forest road into the straight motel
    # approach replaces the alternating offsets that made the old drive
    # double back and feel as if it was circling.
    (30000.0, 2600.0, 74.0), (27500.0, 2850.0, 74.0),
    (23500.0, 2650.0, 74.0), (20000.0, 1850.0, 74.0),
    (16500.0, 850.0, 74.0), (13000.0, 100.0, 74.0),
    (9500.0, -420.0, 74.0), (6200.0, -334.0, 74.0),
]
ROAD_PTS = PTS + [
    (4700.0, -334.0, 74.0), (1450.0, -334.0, 74.0),
]
ARRIVAL_PARKING = (1450.0, -334.0, 74.0)
SEQ_END_FRAME = 576  # 24 seconds: the road film hands control back before the motel turn.

def by_label(label):
    return next((a for a in AS.get_all_level_actors() if a.get_actor_label() == label), None)

def tag(actor, *values):
    actor.set_editor_property("tags", [unreal.Name(v) for v in values])

def add_tag(actor, value):
    values = [str(v) for v in actor.get_editor_property("tags")]
    if value not in values:
        values.append(value)
        actor.set_editor_property("tags", [unreal.Name(v) for v in values])

def spawn_mesh(label, mesh, loc, rotation, scale, material=None, folder="Narrative/Forest Road"):
    actor = by_label(label)
    if actor is None:
        actor = AS.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator())
        actor.set_actor_label(label)
        actor.set_folder_path(folder)
    actor.static_mesh_component.set_static_mesh(mesh)
    if material:
        actor.static_mesh_component.set_material(0, material)
    actor.set_actor_location(unreal.Vector(*loc), False, True)
    actor.set_actor_rotation(rotation, False)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor

def segment(a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    length = math.hypot(dx, dy)
    yaw = math.degrees(math.atan2(dy, dx))
    return length, yaw

def clear_generated_road():
    for actor in list(AS.get_all_level_actors()):
        if actor.get_actor_label().startswith("Chapter One asphalt "):
            AS.destroy_actor(actor)

def add_road(cube, asphalt, route_spline):
    # Lay short overlapping strips along the same spline that the cinematic
    # vehicle follows. This removes the angular block corners from the old
    # waypoint road and keeps the authored path visibly continuous.
    length = route_spline.get_spline_length()
    segments = max(1, int(math.ceil(length / 350.0)))
    for i in range(segments):
        start_distance = length * i / segments
        end_distance = length * (i + 1) / segments
        start = route_spline.get_location_at_distance_along_spline(
            start_distance, unreal.SplineCoordinateSpace.WORLD)
        end = route_spline.get_location_at_distance_along_spline(
            end_distance, unreal.SplineCoordinateSpace.WORLD)
        mid = (start + end) * 0.5
        delta = end - start
        horizontal = math.hypot(delta.x, delta.y)
        yaw = math.degrees(math.atan2(delta.y, delta.x))
        pitch = math.degrees(math.atan2(delta.z, max(horizontal, 1.0)))
        strip_length = math.sqrt(delta.x*delta.x + delta.y*delta.y + delta.z*delta.z)
        road = spawn_mesh("Chapter One asphalt %03d" % i, cube,
            (mid.x, mid.y, mid.z - 70.0), unreal.Rotator(pitch=pitch, yaw=yaw),
            ((strip_length + 45.0) / 100.0, 6.2, .12), asphalt)
        road.static_mesh_component.set_collision_profile_name("BlockAll")
        road.set_folder_path("Narrative/Forest Road/Asphalt")

def add_roadside_land(cube, ground_mat):
    # The road extension sits outside the motel landscape. Give the whole
    # approach a continuous forest floor and broad low relief so the camera
    # never sees a black void between the motel and the road.
    ground = spawn_mesh("Chapter One forest floor", cube, (17000, 0, -82),
        unreal.Rotator(), (1200.0, 1200.0, 1.4), ground_mat)
    ground.static_mesh_component.set_collision_profile_name("BlockAll")
    ground.set_folder_path("Narrative/Forest Road/Terrain")
    for actor in list(AS.get_all_level_actors()):
        if actor.get_actor_label().startswith("Chapter One wooded rise "):
            AS.destroy_actor(actor)

def remove_legacy_cones():
    for actor in list(AS.get_all_level_actors()):
        if actor.get_actor_label().startswith("Roadside pine "):
            AS.destroy_actor(actor)

def add_forest(tree_mesh):
    # Reuse the project's authored fir mesh rather than stacking masked cone
    # primitives; keep its authored bark and needle materials intact.
    count = 0
    for a, b in zip(PTS, PTS[1:]):
        length, _ = segment(a, b)
        steps = max(1, int(length / 800.0))
        dx, dy = b[0] - a[0], b[1] - a[1]
        for step in range(steps + 1):
            t = step / steps
            cx, cy = a[0] + dx*t, a[1] + dy*t
            px, py = -dy / max(length, 1), dx / max(length, 1)
            for row, base_offset in enumerate((1050, 2050, 3150)):
                across = base_offset + (step * 137 + row * 181) % 520
                jitter = ((step * 211 + row * 97) % 390) - 195
                for side in (-1, 1):
                    x, y = cx + px * (side*across+jitter), cy + py * (side*across+jitter)
                    scale = 1.08 + ((step*7 + count*3) % 39) / 100.0
                    idx = count
                    tree = spawn_mesh("Roadside pine %03d" % idx, tree_mesh,
                        (x, y, 0), unreal.Rotator(yaw=(idx*31)%360),
                        (scale, scale, scale), None, "Narrative/Forest Road/Trees")
                    tree.static_mesh_component.set_collision_profile_name("NoCollision")
                    count += 1

def clear_sign_from_driveway():
    # The old sign's stone posts pinched the driveway to less than the sedan's
    # width. Keep the landmark near the entrance while clearing the straight
    # route from the road into the parking apron.
    positions = {
        "Roadside Desert Lantern wooden sign": (2319, -1320, 116),
        "Heavy sign crossbar": (2312, -1320, 291),
        "Roadside sign downlight": (2337, -1320, 257),
    }
    plinths = []
    timber_posts = []
    for actor in list(AS.get_all_level_actors()):
        label = actor.get_actor_label()
        if label in positions:
            actor.set_actor_location(unreal.Vector(*positions[label]), False, True)
        elif label == "Fieldstone sign plinth":
            location = actor.get_actor_location()
            if abs(location.x - 2312) < 5:
                plinths.append(actor)
        elif label == "Roadside timber post":
            location = actor.get_actor_location()
            if abs(location.x - 2312) < 5:
                timber_posts.append(actor)
    for actor, y in zip(sorted(plinths, key=lambda item: item.get_actor_location().y), (-1437, -1203)):
        actor.set_actor_location(unreal.Vector(2312, y, 32), False, True)
    for actor, y in zip(sorted(timber_posts, key=lambda item: item.get_actor_location().y), (-1437, -1203)):
        actor.set_actor_location(unreal.Vector(2312, y, 175), False, True)

def add_camera(label, location, target, focal_length=35):
    camera_number = int(label.split("_")[1])
    camera_tag = "EvergreenOpeningCamera=%02d" % camera_number
    cam = by_label(label)
    if cam is None:
        cam = next((actor for actor in AS.get_all_level_actors()
            if camera_tag in [str(value) for value in actor.get_editor_property("tags")]), None)
    if cam is None:
        cam = AS.spawn_actor_from_class(unreal.CineCameraActor, unreal.Vector(*location), unreal.Rotator())
    cam.set_actor_label(label)
    start, end = unreal.Vector(*location), unreal.Vector(*target)
    d = end - start
    cam.set_actor_location(start, False, True)
    cam.set_actor_rotation(unreal.Rotator(pitch=math.degrees(math.atan2(d.z, math.hypot(d.x, d.y))),
        yaw=math.degrees(math.atan2(d.y, d.x))), False)
    component = cam.get_cine_camera_component()
    component.set_editor_property("current_focal_length", float(focal_length))
    component.set_editor_property("current_aperture", 4.0)
    cam.set_folder_path("Narrative/Chapter One/Cameras")
    add_tag(cam, camera_tag)
    return cam

def ensure_vehicle():
    matches = [a for a in AS.get_all_level_actors() if "EvergreenVehicle=Player" in
        [str(t) for t in a.get_editor_property("tags")]]
    vehicle = matches[0] if matches else None
    cls = unreal.load_class(None,
        "/Game/CitySampleVehicles/vehicle02_Car/BP_vehicle02_Car.BP_vehicle02_Car_C")
    if not cls:
        raise RuntimeError("The imported City Sample sedan Blueprint is missing")
    if vehicle and vehicle.get_class().get_path_name() != cls.get_path_name():
        AS.destroy_actor(vehicle)
        vehicle = None
    if vehicle is None:
        vehicle = AS.spawn_actor_from_class(cls, unreal.Vector(*ROAD_PTS[0]), unreal.Rotator(yaw=174.29))
    vehicle.set_actor_label("Chapter One player sedan")
    add_tag(vehicle, "EvergreenVehicle=Player")
    add_tag(vehicle, "EvergreenVehicleAsset=VisualChecked")
    vehicle.set_actor_location(unreal.Vector(*ROAD_PTS[0]), False, True)
    vehicle.set_actor_rotation(unreal.Rotator(yaw=174.29), False)
    vehicle.set_folder_path("Narrative/Chapter One/Player Vehicle")
    return vehicle

def ensure_arrival_parking_target():
    target = by_label("Chapter One arrival parking")
    if target is None:
        target = AS.spawn_actor_from_class(unreal.TargetPoint,
            unreal.Vector(*ARRIVAL_PARKING), unreal.Rotator())
        target.set_actor_label("Chapter One arrival parking")
    target.set_actor_location(unreal.Vector(*ARRIVAL_PARKING), False, True)
    target.set_folder_path("Narrative/Chapter One/Arrival")
    add_tag(target, "EvergreenObjective=MotelArrival")
    return target

def ensure_opening_route():
    route = next((a for a in AS.get_all_level_actors()
        if "EvergreenOpeningRoute=ChapterOne" in [str(t) for t in a.get_editor_property("tags")]), None)
    if route is None:
        cls = unreal.load_class(None, "/Script/EvergreenVentures.EvergreenCinematicDriveRoute")
        if not cls:
            raise RuntimeError("EvergreenCinematicDriveRoute class is missing; compile the project first")
        route = AS.spawn_actor_from_class(cls, unreal.Vector(), unreal.Rotator())
        route.set_actor_label("Chapter One continuous road spline")
        tag(route, "EvergreenOpeningRoute=ChapterOne")
    spline = route.get_component_by_class(unreal.SplineComponent)
    if not spline:
        raise RuntimeError("Chapter One route actor has no SplineComponent")
    spline.clear_spline_points(False)
    for index, point in enumerate(ROAD_PTS):
        spline.add_spline_point(unreal.Vector(*point), unreal.SplineCoordinateSpace.LOCAL, False)
        spline.set_spline_point_type(index, unreal.SplinePointType.CURVE, False)
    spline.set_closed_loop(False, False)
    spline.update_spline()
    route.set_folder_path("Narrative/Chapter One/Route")
    return route, spline

def build_sequence(cameras):
    if unreal.EditorAssetLibrary.does_asset_exist(SEQ_PATH):
        unreal.EditorAssetLibrary.delete_asset(SEQ_PATH)
    sequence = ASSET_TOOLS.create_asset("LS_ChapterOneArrival", ROOT + "/Sequences",
        unreal.LevelSequence, unreal.LevelSequenceFactoryNew())
    sequence.set_display_rate(unreal.FrameRate(24, 1))
    sequence.set_playback_start(0)
    sequence.set_playback_end(SEQ_END_FRAME)
    sequence.set_tick_resolution(unreal.FrameRate(24, 1))
    cut_track = sequence.add_track(unreal.MovieSceneCameraCutTrack)
    for label, camera, start, end in cameras:
        binding = sequence.add_possessable(camera)
        section = cut_track.add_section()
        section.set_range(start, end)
        section.set_camera_binding_id(sequence.get_binding_id(binding))
    if not unreal.EditorAssetLibrary.save_loaded_asset(sequence):
        raise RuntimeError("Failed to save Level Sequence")
    return sequence

def import_voice_assets():
    source_dir = pathlib.Path(unreal.Paths.project_content_dir()) / "Evergreen/Narrative/SourceAudio"
    if not source_dir.exists():
        raise RuntimeError("WAV source audio is missing at " + str(source_dir))
    tasks = []
    for wav in sorted(source_dir.glob("*.wav")):
        task = unreal.AssetImportTask()
        task.set_editor_properties({"filename": str(wav), "destination_path": ROOT + "/Audio",
            "destination_name": "SW_" + wav.stem, "automated": True,
            "replace_existing": True, "save": True})
        tasks.append(task)
    ASSET_TOOLS.import_asset_tasks(tasks)
    missing = [task.get_editor_property("destination_name") for task in tasks
        if not unreal.EditorAssetLibrary.does_asset_exist(ROOT + "/Audio/" + task.get_editor_property("destination_name"))]
    if missing:
        raise RuntimeError("SoundWave import did not create: " + repr(missing))

def main():
    world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    if not world: raise RuntimeError("Could not load " + MAP)
    for label in ("Open registration book", "Cart loaded with towels and cleaning kit"):
        actor = by_label(label)
        if actor:
            add_tag(actor, "EvergreenActorLabel=" + label)
    cube = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
    fir = unreal.load_asset("/Game/Evergreen/Reception/Meshes/SM_WindowFir")
    if not fir:
        fir = unreal.load_asset("/Game/Evergreen/Reception/Meshes/SM_WindowPine")
    asphalt = unreal.load_asset("/Game/Evergreen/Reception/Materials/MI_Asphalt")
    # MI_Leaf is an alpha-cutout foliage shader; using it on terrain produces
    # transparent holes. MI_Green is the same project's solid opaque surface.
    ground = unreal.load_asset("/Game/Evergreen/Reception/Materials/MI_Green")
    if not cube or not fir or not asphalt or not ground:
        raise RuntimeError("Missing required road, fir mesh, or terrain material")
    remove_legacy_cones()
    route_actor, route_spline = ensure_opening_route()
    clear_generated_road()
    add_road(cube, asphalt, route_spline)
    add_roadside_land(cube, ground)
    add_forest(fir)
    clear_sign_from_driveway()
    vehicle = ensure_vehicle()
    ensure_arrival_parking_target()
    # Camera angles: forest establish, exterior tracking, driver over-shoulder,
    # approach to sign, then a held arrival shot near the motel.
    cams = [
        ("Cine_01_ForestEstablish", add_camera("Cine_01_ForestEstablish", (32000, 2600, 3200), (25000, 1200, -800), 28), 0, 72),
        ("Cine_02_Tracking", add_camera("Cine_02_Tracking", (0, 0, 0), (0, 0, 0), 35), 72, 150),
        ("Cine_03_Dashboard", add_camera("Cine_03_Dashboard", (0, 0, 0), (0, 0, 0), 35), 150, 408),
        ("Cine_04_RoadsideBend", add_camera("Cine_04_RoadsideBend", (16000, -2400, 850), (15500, 0, 110), 35), 408, 492),
        ("Cine_05_ForestHandoff", add_camera("Cine_05_ForestHandoff", (0, 0, 0), (0, 0, 0), 35), 492, SEQ_END_FRAME),
    ]
    tracking = cams[1][1]
    tracking.attach_to_actor(vehicle, unreal.Name(""), unreal.AttachmentRule.KEEP_WORLD,
        unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
    tracking.set_actor_relative_location(unreal.Vector(-950, -560, 280), False, True)
    tracking.set_actor_relative_rotation(unreal.Rotator(pitch=-13, yaw=30, roll=0), False, True)
    dash = cams[2][1]
    dash.attach_to_actor(vehicle, unreal.Name(""), unreal.AttachmentRule.KEEP_RELATIVE,
        unreal.AttachmentRule.KEEP_RELATIVE, unreal.AttachmentRule.KEEP_RELATIVE, False)
    # Put the lens at the passenger shoulder and aim across at the actual
    # protagonist. The former forward-facing dash shot showed only the road.
    dash.set_actor_relative_location(unreal.Vector(0, 90, 115), False, True)
    dash.set_actor_relative_rotation(unreal.Rotator(pitch=-6, yaw=-95, roll=0), False, True)
    handoff = cams[4][1]
    handoff.attach_to_actor(vehicle, unreal.Name(""), unreal.AttachmentRule.KEEP_WORLD,
        unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
    handoff.set_actor_relative_location(unreal.Vector(-1100, 620, 340), False, True)
    handoff.set_actor_relative_rotation(unreal.Rotator(pitch=-11, yaw=-22, roll=0), False, True)
    sequence = build_sequence(cams)
    import_voice_assets()
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP):
        raise RuntimeError("Failed to save map with the Chapter One road")
    unreal.log("Chapter One sequence saved: " + sequence.get_path_name())
    unreal.log("Forest road spline length: %.1f cm, %d control points, end=%s" % (
        route_spline.get_spline_length(), route_spline.get_number_of_spline_points(), str(ROAD_PTS[-1])))

if __name__ == "__main__":
    main()
    # Apply the current exterior-only arrival flow after any route rebuild.
    import runpy
    runpy.run_path(str(pathlib.Path(__file__).with_name('RestoreExteriorOpening.py')))
