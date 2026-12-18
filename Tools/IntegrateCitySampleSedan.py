import math
import unreal
from pathlib import Path

PROJECT = r'C:/Users/elain/UnrealBuild/EvergreenVentures-ReceptionMilestone'
MAP = '/Game/Evergreen/Maps/DesertLantern_Motel'
BASE_BP = '/Game/CitySampleVehicles/Blueprint/BP_Vehicle'
CAR_BP = '/Game/CitySampleVehicles/vehicle02_Car/BP_vehicle02_Car'
SEQUENCE = '/Game/Evergreen/Narrative/Sequences/LS_ChapterOneArrival'
CAR_TAG = 'EvergreenVehicle=Player'
VISUAL_TAG = 'EvergreenVehicleAsset=VisualChecked'
ROAD_START = unreal.Vector(30000.0, 2600.0, 74.0)
ROAD_END = unreal.Vector(1450.0, -334.0, 74.0)
ROUTE_HEADING = unreal.Rotator(yaw=174.29)

report = []
def log(*values): report.append(' '.join(str(value) for value in values))
def tagged(tag):
    for actor in unreal.EditorLevelLibrary.get_all_level_actors():
        if tag in [str(item) for item in actor.tags]: return actor
    return None

def save_asset(asset, label):
    if not unreal.EditorAssetLibrary.save_loaded_asset(asset):
        raise RuntimeError('Failed to save ' + label)
    log('SAVED_ASSET', label)

# Move the existing City Sample vehicle hierarchy under Evergreen's vehicle
# control class. It remains AWheeledVehiclePawn based and keeps its authored
# mesh, materials, wheels, suspension, camera, and child Blueprint setup.
base = unreal.load_asset(BASE_BP)
child = unreal.load_asset(CAR_BP)
parent_class = unreal.load_class(None, '/Script/EvergreenVentures.EvergreenPocVehiclePawn')
if not base or not child or not parent_class:
    raise RuntimeError('Missing imported City Sample vehicle or Evergreen vehicle gameplay class')
current_parent = unreal.BlueprintEditorLibrary.get_blueprint_parent_class(base)
log('BASE_PARENT_BEFORE', current_parent.get_path_name() if current_parent else None)
if not current_parent or current_parent.get_path_name() != parent_class.get_path_name():
    unreal.BlueprintEditorLibrary.reparent_blueprint(base, parent_class)
    unreal.BlueprintEditorLibrary.compile_blueprint(base)
    save_asset(base, BASE_BP)
else:
    log('BASE_ALREADY_REPARENTED')
unreal.BlueprintEditorLibrary.compile_blueprint(child)
save_asset(child, CAR_BP)
new_parent = unreal.BlueprintEditorLibrary.get_blueprint_parent_class(base)
log('BASE_PARENT_AFTER', new_parent.get_path_name() if new_parent else None)

world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world: raise RuntimeError('Could not load ' + MAP)
actors = unreal.EditorLevelLibrary.get_all_level_actors()
cameras = {}
for actor in actors:
    for item in actor.tags:
        text = str(item)
        if text.startswith('EvergreenOpeningCamera='):
            cameras[text] = actor
for index in range(1, 6):
    key = 'EvergreenOpeningCamera=%02d' % index
    if key not in cameras: raise RuntimeError('Missing opening camera ' + key)

vehicles = [a for a in actors if CAR_TAG in [str(t) for t in a.tags]]
for camera_key in ['EvergreenOpeningCamera=02', 'EvergreenOpeningCamera=03']:
    try: cameras[camera_key].detach_from_actor(unreal.DetachmentTransformRules.KEEP_WORLD_TRANSFORM)
    except Exception: pass
for actor in vehicles:
    unreal.EditorLevelLibrary.destroy_actor(actor)

car_class = unreal.load_class(None, CAR_BP + '.' + CAR_BP.rsplit('/', 1)[1] + '_C')
if not car_class: raise RuntimeError('Could not load the City Sample sedan generated class')
car = unreal.EditorLevelLibrary.spawn_actor_from_class(car_class, ROAD_START, ROUTE_HEADING)
if not car: raise RuntimeError('Failed to place the City Sample sedan')
car.set_actor_label('Chapter One player sedan')
car.set_folder_path('Narrative/Chapter One/Player Vehicle')
all_tags = [str(item) for item in car.tags]
for value in [CAR_TAG, VISUAL_TAG]:
    if value not in all_tags: all_tags.append(value)
car.set_editor_property('tags', [unreal.Name(value) for value in all_tags])

# Reattach existing authored shots to the imported car; no camera actors are duplicated.
for key, relative_location, relative_rotation in [
    ('EvergreenOpeningCamera=02', unreal.Vector(-950, -560, 280), unreal.Rotator(pitch=-13, yaw=30)),
    ('EvergreenOpeningCamera=03', unreal.Vector(42, 36, 56), unreal.Rotator()),
    ('EvergreenOpeningCamera=05', unreal.Vector(-1100, 620, 340), unreal.Rotator(pitch=-11, yaw=-22)),
]:
    camera = cameras[key]
    if key == 'EvergreenOpeningCamera=05': camera.set_actor_label('Cine_05_ForestHandoff')
    camera.attach_to_actor(car, unreal.Name(''), unreal.AttachmentRule.KEEP_WORLD,
        unreal.AttachmentRule.KEEP_WORLD, unreal.AttachmentRule.KEEP_WORLD, False)
    camera.set_actor_relative_location(relative_location, False, True)
    camera.set_actor_relative_rotation(relative_rotation, False, True)

# Camera 4 covers the forest bend at the scripted-to-player handoff.
roadside = cameras['EvergreenOpeningCamera=04']
roadside.set_actor_label('Cine_04_RoadsideBend')
roadside_location = unreal.Vector(16000, -2400, 850)
target = unreal.Vector(15500, 0, 110)
delta = target - roadside_location
roadside.set_actor_location(roadside_location, False, True)
roadside.set_actor_rotation(unreal.Rotator(
    pitch=math.degrees(math.atan2(delta.z, math.hypot(delta.x, delta.y))),
    yaw=math.degrees(math.atan2(delta.y, delta.x))), False)

sequence = unreal.load_asset(SEQUENCE)
if not sequence: raise RuntimeError('Missing opening Level Sequence ' + SEQUENCE)
sequence.set_playback_start(0)
sequence.set_playback_end(576)
cut_tracks = [track for track in sequence.get_tracks()
    if isinstance(track, unreal.MovieSceneCameraCutTrack)]
if not cut_tracks: raise RuntimeError('Opening Level Sequence has no camera cut track')
sections = cut_tracks[0].get_sections()
if len(sections) != 5: raise RuntimeError('Expected 5 authored camera cuts, found %d' % len(sections))
for section, start, end in zip(sections, [0, 72, 150, 408, 492], [72, 150, 408, 492, 576]):
    section.set_range(start, end)
save_asset(sequence, SEQUENCE)
if not unreal.EditorLoadingAndSavingUtils.save_map(world, MAP):
    raise RuntimeError('Failed to save map with the imported sedan')

mesh_component = car.get_component_by_class(unreal.SkeletalMeshComponent)
mesh = mesh_component.get_skeletal_mesh_asset() if mesh_component else None
movement = car.get_component_by_class(unreal.ChaosVehicleMovementComponent)
log('MAP_SAVED', MAP)
log('CAR_CLASS', car.get_class().get_path_name())
log('CAR_MESH', mesh.get_path_name() if mesh else None)
log('MOVEMENT_CLASS', movement.get_class().get_path_name() if movement else None)
log('CAR_TAGS', [str(t) for t in car.tags])
log('CAMERA_COUNT', len(cameras), 'CUTS', len(sections), 'SEQUENCE_END', 576)
Path(PROJECT + '/Saved/CitySampleVehicleIntegration.txt').write_text('\n'.join(report), encoding='utf-8')
unreal.log('City Sample sedan integration completed')

# Keep migrations consistent with the complete exterior arrival film.
import runpy
runpy.run_path(str(Path(__file__).with_name('RestoreExteriorOpening.py')))
