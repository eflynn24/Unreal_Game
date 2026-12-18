import unreal
from pathlib import Path
out=[]
def log(*x): out.append(' '.join(str(v) for v in x))
unreal.EditorLevelLibrary.load_level('/Game/Evergreen/Maps/DesertLantern_Motel')
car=next((a for a in unreal.EditorLevelLibrary.get_all_level_actors() if 'EvergreenVehicle=Player' in [str(t) for t in a.tags]),None)
log('CAR',car.get_actor_label() if car else None,car.get_class().get_path_name() if car else None)
if car:
 log('TAGS',[str(t) for t in car.tags])
 for c in car.get_components_by_class(unreal.ActorComponent):
  log('COMP',c.get_name(),c.get_class().get_path_name())
  if isinstance(c,unreal.SkeletalMeshComponent):
   mesh=c.get_skeletal_mesh_asset(); log('MESH',mesh.get_path_name() if mesh else None)
  if isinstance(c,unreal.ChaosVehicleMovementComponent):
   log('MOVEMENT',c.get_class().get_path_name())
   try: log('WHEEL_SETUPS',len(c.get_editor_property('wheel_setups')))
   except Exception as e: log('WHEELSETUPERR',repr(e))
for actor in unreal.EditorLevelLibrary.get_all_level_actors():
 for tag in actor.tags:
  if str(tag).startswith('EvergreenOpeningCamera='):
   parent=actor.get_attach_parent_actor()
   log('CAMERA',str(tag),actor.get_actor_label(),'parent',parent.get_actor_label() if parent else None,'loc',actor.get_actor_location())
seq=unreal.load_asset('/Game/Evergreen/Narrative/Sequences/LS_ChapterOneArrival')
log('SEQUENCE_END',seq.get_playback_end())
for track in seq.find_tracks_by_exact_type(unreal.MovieSceneCameraCutTrack):
 for section in track.get_sections():
  try: log('CUT',section.get_range())
  except Exception as e: log('CUTERR',repr(e))
base=unreal.load_asset('/Game/CitySampleVehicles/Blueprint/BP_Vehicle')
child=unreal.load_asset('/Game/CitySampleVehicles/vehicle02_Car/BP_vehicle02_Car')
log('BASE_PARENT',unreal.BlueprintEditorLibrary.get_blueprint_parent_class(base).get_path_name())
log('CAR_BLUEPRINT_PARENT',unreal.BlueprintEditorLibrary.get_blueprint_parent_class(child).get_path_name())
Path(r'C:/Users/elain/UnrealBuild/EvergreenVentures-ReceptionMilestone/Saved/FinalOpeningAudit.txt').write_text('\n'.join(out),encoding='utf-8')
