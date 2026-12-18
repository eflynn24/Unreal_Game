import unreal,json
from pathlib import Path
w=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);changes=[]
for a in sub.get_all_level_actors():
 if a.get_actor_label()=='Employee chair':
  changes.append({'actor':a.get_actor_label(),'before':str(a.get_actor_location()),'after':[455,-460,0]});a.set_actor_location(unreal.Vector(455,-460,0),False,False)
 if any(str(t)=='EvergreenInteractable=Supplies' for t in a.tags):
  changes.append({'actor':a.get_actor_label(),'before':str(a.get_actor_location()),'after':[552,-450,90]});a.set_actor_location(unreal.Vector(552,-450,90),False,False)
 if a.get_actor_label()=='Cart loaded with towels and cleaning kit':
  changes.append({'actor':a.get_actor_label(),'before':str(a.get_actor_location()),'after':[680,-500,0]});a.set_actor_location(unreal.Vector(680,-500,0),False,False)
  for c in a.get_components_by_class(unreal.PrimitiveComponent):c.set_editor_property('mobility',unreal.ComponentMobility.MOVABLE);c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);c.set_editor_property('can_ever_affect_navigation',False)
if not any(a.get_actor_label()=='Reception clean linen shelf' for a in sub.get_all_level_actors()):
 a=sub.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(450,-604,0));a.set_actor_label('Reception clean linen shelf');a.static_mesh_component.set_static_mesh(unreal.load_asset('/Game/Evergreen/Motel/Meshes/SM_LinenShelves'));a.set_actor_scale3d(unreal.Vector(.77,.77,.88))
unreal.EvergreenMigrationEditorLibrary.build_motel_navigation();unreal.EditorLoadingAndSavingUtils.save_map(w,'/Game/Evergreen/Maps/DesertLantern_Motel');Path(unreal.Paths.project_dir(),'Saved/StorageAlignmentChanges.json').write_text(json.dumps(changes,indent=2))
