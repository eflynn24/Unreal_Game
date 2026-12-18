"""Refine the saved native motel without rerunning its one-time builder."""
import json
import math
from pathlib import Path
import unreal
import CreateReceptionMilestone as reception
import CreateMotelMilestone as motel

MAP = "/Game/Evergreen/Maps/DesertLantern_Motel"
EDITOR = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
MESH = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")


def find(label):
    return next((a for a in EDITOR.get_all_level_actors() if a.get_actor_label() == label), None)


def matches(label):
    return [a for a in EDITOR.get_all_level_actors() if a.get_actor_label() == label]


def world(origin, yaw, local):
    x, y, z = local
    angle = math.radians(yaw)
    return (origin[0] + x * math.cos(angle) - y * math.sin(angle),
            origin[1] + x * math.sin(angle) + y * math.cos(angle), origin[2] + z)


def local(point, origin, yaw):
    dx, dy = point.x - origin[0], point.y - origin[1]
    angle = math.radians(yaw)
    return dx * math.cos(angle) + dy * math.sin(angle), -dx * math.sin(angle) + dy * math.cos(angle)


def place(actor, xyz, yaw=None, scale=None):
    actor.set_actor_location(unreal.Vector(*xyz), False, True)
    if yaw is not None:
        actor.set_actor_rotation(unreal.Rotator(yaw=yaw), False)
    if scale is not None:
        actor.set_actor_scale3d(unreal.Vector(*scale))


def tag(actor, *values):
    actor.set_editor_property("tags", [unreal.Name(value) for value in values])


def destroy(actor):
    for child in actor.get_attached_actors(False, True):
        if unreal.SystemLibrary.is_valid(child):
            child.destroy_actor()
    actor.destroy_actor()


def beam(label, start, end, dimensions, finish, folder, actor=None):
    actor = actor or find(label)
    if actor is None:
        actor = EDITOR.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*start), unreal.Rotator())
        actor.set_actor_label(label)
        actor.set_folder_path(folder)
        actor.static_mesh_component.set_static_mesh(MESH)
    dx, dy, dz = end[0] - start[0], end[1] - start[1], end[2] - start[2]
    length = math.sqrt(dx * dx + dy * dy + dz * dz)
    yaw = math.degrees(math.atan2(dy, dx))
    pitch = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
    actor.set_actor_location(unreal.Vector((start[0] + end[0]) * .5, (start[1] + end[1]) * .5,
                                           (start[2] + end[2]) * .5), False, True)
    actor.set_actor_rotation(unreal.Rotator(pitch=pitch, yaw=yaw), False)
    actor.set_actor_scale3d(unreal.Vector(length / 100.0, dimensions[0] / 100.0, dimensions[1] / 100.0))
    actor.static_mesh_component.set_material(0, finish)
    actor.static_mesh_component.set_collision_profile_name("NoCollision")
    return actor


def configure_stairs():
    green = reception.ASSET.load_asset(motel.ROOT + "/Materials/MI_Green")
    walnut = reception.ASSET.load_asset(motel.ROOT + "/Materials/MI_Walnut")
    flights = [
        ((765, -960, 0), 0, "Motel/Main two-storey wing/Exterior stairs"),
        ((1175, -2833, 0), 90, "Motel/Courtyard wing/Exterior stairs"),
    ]
    for wing_origin, yaw, folder in flights:
        stair_origin = world(wing_origin, yaw, (297, 678, 0))
        handrails = [a for a in matches("Sloped stair handrail") if str(a.get_folder_path()) == folder]
        if len(handrails) != 2:
            unreal.log_warning("Expected two stair handrails in " + folder + ", found " + str(len(handrails)))
            continue
        ends_by_side = []
        for x in (-70, 70):
            low = world(stair_origin, yaw, (x, 67, 109))
            high = world(stair_origin, yaw, (x, -425, 420))
            ends_by_side.append((x, low, high))
        for actor in handrails:
            lx, _ = local(actor.get_actor_location(), stair_origin, yaw)
            x, low, high = min(ends_by_side, key=lambda entry: abs(entry[0] - lx))
            beam("Sloped stair handrail", low, high, (11, 13), green, folder, actor)
            ends_by_side.remove((x, low, high))

        for actor in [a for a in EDITOR.get_all_level_actors()
                      if a.get_actor_label().startswith("Stair side baluster") and str(a.get_folder_path()) == folder]:
            actor.destroy_actor()
        for actor in [a for a in EDITOR.get_all_level_actors()
                      if a.get_actor_label().startswith("Stair timber stringer") and str(a.get_folder_path()) == folder]:
            actor.destroy_actor()
        for side_index, x in enumerate((-70, 70)):
            low_rail = world(stair_origin, yaw, (x, 67, 25))
            high_rail = world(stair_origin, yaw, (x, -425, 334))
            beam("Stair timber stringer", low_rail, high_rail, (18, 28), walnut, folder)
            for step in range(17):
                y = 55.0 - step * 29.0
                z = 58.0 + step * (314.0 / 17.0)
                at = world(stair_origin, yaw, (x, y, z))
                baluster = EDITOR.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*at), unreal.Rotator())
                baluster.set_actor_label("Stair side baluster %d %02d" % (side_index, step))
                baluster.set_folder_path(folder)
                baluster.static_mesh_component.set_static_mesh(MESH)
                baluster.static_mesh_component.set_material(0, green)
                baluster.static_mesh_component.set_collision_profile_name("NoCollision")
                baluster.set_actor_scale3d(unreal.Vector(.06, .06, .96))

        connector_rails = [a for a in matches("Connector guard rail") if str(a.get_folder_path()) == folder]
        for actor in connector_rails:
            actor.set_actor_location(unreal.Vector(*world(wing_origin, yaw,
                (264, 296, 413))), False, True)
            actor.set_actor_scale3d(unreal.Vector(1.98, .09, .10))
            actor.static_mesh_component.set_collision_profile_name("NoCollision")
        connector_pickets = [a for a in matches("Connector guard picket") if str(a.get_folder_path()) == folder]
        connector_pickets.sort(key=lambda a: local(a.get_actor_location(), wing_origin, yaw)[0])
        for index, actor in enumerate(connector_pickets):
            actor.set_actor_location(unreal.Vector(*world(wing_origin, yaw,
                (178 + index * 13.3, 296, 363))), False, True)
            actor.set_actor_scale3d(unreal.Vector(.05, .06, .96))
            actor.static_mesh_component.set_collision_profile_name("NoCollision")


def configure_reception_and_storage():
    computer = find("Beige CRT and keyboard")
    if computer:
        location = computer.get_actor_location()
        computer.set_actor_location(unreal.Vector(location.x, -137, location.z), False, True)
        rotation = computer.get_actor_rotation()
        computer.set_actor_rotation(unreal.Rotator(pitch=rotation.pitch, yaw=rotation.yaw + 90,
                                                    roll=rotation.roll), False)
        unreal.log("Reception CRT rotated 90 degrees toward the staff side.")

    to_remove = {
        "Supplies room slab", "Supplies back wall", "Supplies side wall", "Laundry partition",
        "Supplies front wall west", "Service wall between door and window", "Service window wall",
        "Supplies entrance head", "Supplies canopy", "Service window glass",
        "Supply room service door hinge", "Supply room lettering", "Supply room work table",
        "Laundry machine", "Supplies exterior sconce", "Housekeeping workroom light",
        "Clean towels and housekeeping inventory", "Restock closet inventory",
        "Rolling clean linen cart", "Employee writing console", "Employee records", "Employee chair",
    }
    loaded_cart = find("Cart loaded with towels and cleaning kit")
    if loaded_cart:
        place(loaded_cart, (624, -520, 0), 90, (.9, .9, .9))
        loaded_cart.set_folder_path("Motel/Reception operations/Housekeeping cart")
    for label in to_remove:
        actor = find(label)
        if actor:
            destroy(actor)

    office = find("Office plaque")
    if office:
        office.text_render.set_text(unreal.Text("LINENS + HOUSEKEEPING"))
        office.text_render.set_world_size(6.0)

    shelves = [a for a in EDITOR.get_all_level_actors()
               if a.get_actor_label() in ("Clean towels and housekeeping inventory", "Restock closet inventory")]
    # The two motel-native shelves were moved before old yard storage is removed.
    for index, actor in enumerate(shelves):
        place(actor, (478 + index * 126, -605, 0), 0, (.76, .76, .88))

    # Idempotently place two stocked native shelves in the office. Existing shelves are relocated above.
    for label, mesh_label, xyz, scale in (
        ("Reception linen shelf west", "SM_LinenShelves", (477, -604, 0), (.77, .77, .88)),
        ("Reception linen shelf east", "SM_LinenShelves", (623, -604, 0), (.77, .77, .88)),
    ):
        actor = find(label)
        if actor is None:
            mesh = reception.ASSET.load_asset(motel.ROOT + "/Meshes/" + mesh_label)
            actor = reception.authored(mesh, label, xyz, 0, scale, True, "Motel/Reception operations/Storage")
        else:
            place(actor, xyz, 0, scale)

    marker = find("Supplies inventory interaction")
    if marker is None:
        marker = reception.actor(unreal.TargetPoint, "Supplies inventory interaction", (552, -445, 90),
                                 folder="Motel/Reception operations/Gameplay")
    place(marker, (552, -450, 90))
    tag(marker, "EvergreenInteractable=Supplies", "EvergreenBusinessId=property:RoadsideMotel")

    for label, tag_value, xyz in (
        ("Room 101 bed turnover interaction", "EvergreenRoomService=Start", (650, -1040, 90)),
        ("Room 101 bathroom reset interaction", "EvergreenRoomService=Finish", (300, -826, 90)),
    ):
        actor = find(label)
        if actor is None:
            actor = reception.actor(unreal.TargetPoint, label, xyz, folder="Motel/Main two-storey wing/Room 101/Gameplay")
        place(actor, xyz)
        tag(actor, tag_value, "EvergreenRoomId=room_01")

    # The old office door remains a working hinged door, now labeled for the back-of-house stock room.
    office_door = find("Employee office door hinge")
    if office_door:
        tag(office_door, "EvergreenInteractable=Door", "EvergreenDoorId=Employee_office_door",
            "EvergreenBusinessId=property:RoadsideMotel")


def add_camera(label, location, target, fov=78):
    camera = find(label)
    if camera is None:
        camera = reception.actor(unreal.CameraActor, label, location, folder="Motel/Development cameras")
    start, end = unreal.Vector(*location), unreal.Vector(*target)
    dx, dy, dz = end.x - start.x, end.y - start.y, end.z - start.z
    camera.set_actor_rotation(unreal.Rotator(pitch=math.degrees(math.atan2(dz, math.hypot(dx, dy))),
        yaw=math.degrees(math.atan2(dy, dx))), False)
    camera.camera_component.set_field_of_view(fov)
    return camera


def main():
    world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
    if not world:
        raise RuntimeError("Could not open the saved native motel map " + MAP)
    configure_reception_and_storage()
    configure_stairs()
    add_camera("Motel stair and railing reference", (1340, -450, 500), (1058, -520, 210))
    add_camera("Reception operations room reference", (397, -476, 184), (558, -589, 86))
    add_camera("Reception computer staff-side reference", (350, -230, 218), (149, -136, 113))
    report = {
        "map": MAP,
        "revision": "motel operations layout",
        "roomServiceMarkers": [a.get_actor_label() for a in EDITOR.get_all_level_actors()
                               if any(str(t).startswith("EvergreenRoomService=") for t in a.get_editor_property("tags"))],
        "stairFlights": 2,
        "storageRoom": "Employee office adjacent to reception, now LINENS + HOUSEKEEPING",
        "playerSpawn": "preserved reception start",
    }
    if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP):
        raise RuntimeError("Failed to save refined motel map")
    Path(unreal.Paths.project_saved_dir(), "MotelOperationsRefinement.json").write_text(
        json.dumps(report, indent=2), encoding="utf-8")
    unreal.log("Saved motel operations refinement: " + json.dumps(report))


if __name__ == "__main__":
    main()
