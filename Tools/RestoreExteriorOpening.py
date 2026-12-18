"""Restore car-only Chapter One shots and spawn the gameplay player at arrival."""
import math
import pathlib
import unreal

MAP = '/Game/Evergreen/Maps/DesertLantern_Motel'
SEQUENCE = '/Game/Evergreen/Narrative/Sequences/LS_ChapterOneArrival'
world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world:
    raise RuntimeError('Could not load motel map')
subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = subsystem.get_all_level_actors()
def tagged(tag):
    return next((a for a in actors if tag in [str(t) for t in a.tags]), None)
car = tagged('EvergreenVehicle=Player')
route = tagged('EvergreenOpeningRoute=ChapterOne')
if not car or not route:
    raise RuntimeError('Imported City Sample car or opening route is missing')
if not car.get_class().get_path_name().startswith('/Game/CitySampleVehicles/vehicle02_Car/'):
    raise RuntimeError('The opening must use the imported sedan Blueprint')
car.set_actor_hidden_in_game(False)
car.set_actor_location(unreal.Vector(30000, 2600, 74), False, True)
car.set_actor_rotation(unreal.Rotator(yaw=354.29), True)
# Preserve the existing forest road; extend its last straight into one parking turn.
spline = route.get_component_by_class(unreal.SplineComponent)
points = [(30000,2600,74),(27500,2850,74),(23500,2650,74),(20000,1850,74),
          (16500,850,74),(13000,100,74),(9500,-420,74),(6200,-334,74),
          (4700,-334,74),(2600,-334,74),(1850,-220,74),(1450,220,74)]
spline.clear_spline_points(False)
for index, point in enumerate(points):
    spline.add_spline_point(unreal.Vector(*point), unreal.SplineCoordinateSpace.WORLD, False)
    spline.set_spline_point_type(index, unreal.SplinePointType.CURVE, False)
spline.set_closed_loop(False, True)
parking = tagged('EvergreenObjective=MotelArrival')
if parking:
    parking.set_actor_location(unreal.Vector(1450,220,74), False, True)
    parking.set_actor_rotation(unreal.Rotator(yaw=75), True)
shots = [
    (1, 'Cine_01_ForestEstablish', (30500,500,1500), False, 0,72,32),
    (2, 'Cine_02_ExteriorTracking', (-850,-520,300), True, 72,240,40),
    (3, 'Cine_03_ExteriorRoad', (650,700,320), True, 240,624,40),
    (4, 'Cine_04_MotelApproach', (-800,600,380), True, 624,816,40),
    (5, 'Cine_05_MotelParking', (2050,-1200,650), False, 816,1056,35),
]
sequence = unreal.load_asset(SEQUENCE)
if not sequence:
    raise RuntimeError('Opening Level Sequence is missing')
# Replace bindings and cuts together so no cut retains an obsolete actor path.
for track in list(sequence.get_tracks()):
    sequence.remove_track(track)
for binding in list(sequence.get_bindings()):
    binding.remove()
sequence.set_display_rate(unreal.FrameRate(24,1))
sequence.set_tick_resolution(unreal.FrameRate(24,1))
sequence.set_playback_start(0)
sequence.set_playback_end(1056)
cut_track = sequence.add_track(unreal.MovieSceneCameraCutTrack)
for number, label, location, mounted, start, end, focal in shots:
    camera = tagged('EvergreenOpeningCamera=%02d' % number)
    if not camera:
        raise RuntimeError('Missing opening camera %02d' % number)
    camera.detach_from_actor(unreal.DetachmentRule.KEEP_WORLD, unreal.DetachmentRule.KEEP_WORLD, unreal.DetachmentRule.KEEP_WORLD)
    camera.set_actor_label(label)
    if mounted:
        camera.attach_to_actor(car, unreal.Name(''), unreal.AttachmentRule.KEEP_WORLD,
            unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
        camera.set_actor_relative_location(unreal.Vector(*location), False, True)
    else:
        camera.set_actor_location(unreal.Vector(*location), False, True)
    delta = car.get_actor_location() + unreal.Vector(0,0,70) - camera.get_actor_location()
    camera.set_actor_rotation(unreal.Rotator(pitch=math.degrees(math.atan2(delta.z, math.hypot(delta.x,delta.y))),
        yaw=math.degrees(math.atan2(delta.y,delta.x))), True)
    component = camera.get_cine_camera_component()
    component.set_editor_property('current_focal_length', float(focal))
    component.set_editor_property('current_aperture', 8.0)
    focus = component.get_editor_property('focus_settings')
    focus.set_editor_property('focus_method', unreal.CameraFocusMethod.DISABLE)
    component.set_editor_property('focus_settings', focus)
    binding = sequence.add_possessable(camera)
    section = cut_track.add_section()
    section.set_range(start,end)
    section.set_camera_binding_id(sequence.get_binding_id(binding))
if not unreal.EditorAssetLibrary.save_loaded_asset(sequence):
    raise RuntimeError('Could not save exterior sequence')
if not unreal.EditorLoadingAndSavingUtils.save_map(world,MAP):
    raise RuntimeError('Could not save exterior opening map')
report = ['CAR '+car.get_class().get_path_name(), 'ROUTE_LENGTH %.2f' % spline.get_spline_length(),
    'PARKING '+str(spline.get_location_at_distance_along_spline(spline.get_spline_length(),unreal.SplineCoordinateSpace.WORLD)),
    'SEQUENCE '+SEQUENCE, 'DURATION 44 seconds', 'CAMERAS 5 exterior shots; assembled Ellie seated in the actual vehicle']
blend = unreal.EvergreenMigrationEditorLibrary.create_motel_locomotion_blend_space()
if not blend:
    raise RuntimeError('Could not create the Game Animation Sample locomotion blend')
report.append('LOCOMOTION '+blend.get_path_name())
seated = unreal.EvergreenMigrationEditorLibrary.create_seated_driver_animation()
if not seated:
    raise RuntimeError('Could not author the seated pose on the imported rig')
report.append('DRIVER_POSE '+seated.get_path_name())
for folder, name in [('Idle','M_Relaxed_Stand_Idle_Loop'),('Walk','M_Relaxed_Walk_Loop_F'),('Run','M_Relaxed_Run_Loop_F')]:
    clip = unreal.load_asset('/Game/Characters/UEFN_Mannequin/Animations/%s/%s' % (folder,name))
    clip.set_editor_property('force_root_lock',True)
    clip.set_editor_property('enable_root_motion',False)
    unreal.EditorAssetLibrary.save_loaded_asset(clip)
# Record authentic imported mesh components and MetaHuman transforms for review.
for component in car.get_components_by_class(unreal.PrimitiveComponent):
    report.append('CAR_COMPONENT %s hidden=%s visible=%s relative=%s' %
        (component.get_name(), component.get_editor_property('hidden_in_game'), component.is_visible(), component.get_relative_transform()))
for path in ['/Game/MetaHumans/Ellie/BP_Ellie.BP_Ellie_C','/Game/MetaHumans/Dean/BP_Dean.BP_Dean_C']:
    cls = unreal.load_class(None,path)
    actor = subsystem.spawn_actor_from_class(cls,unreal.Vector(-50000,0,0),unreal.Rotator())
    for part in actor.get_components_by_class(unreal.SkeletalMeshComponent):
        mesh = part.get_skeletal_mesh_asset()
        report.append('HUMAN %s %s mesh=%s relative=%s' % (path,part.get_name(),mesh.get_path_name() if mesh else None,part.get_relative_transform()))
    subsystem.destroy_actor(actor)
pathlib.Path(unreal.Paths.project_saved_dir(), 'ExteriorOpeningIntegration.txt').write_text('\n'.join(report))
unreal.log('Exterior opening saved: actual sedan, complete road-to-parking film, player spawns on arrival.')
