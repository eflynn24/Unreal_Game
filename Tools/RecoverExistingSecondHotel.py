"""Recover the user's existing Riverside Hotel, preserving meshes/materials.
Read original recovered map; copy only this property's existing static geometry.
"""
import unreal,json,math
from pathlib import Path
root=Path(unreal.Paths.project_dir());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
source='/Game/Migration/Maps/DesertLantern_ProofOfConcept';target='/Game/Evergreen/Maps/DesertLantern_Motel';tag='EvergreenRecoveredHotel'
if not unreal.EditorLoadingAndSavingUtils.load_map(source):raise RuntimeError('Recovered two-hotel source map is missing')
records=[]
for a in AS.get_all_level_actors():
 p=a.get_actor_location()
 if not (-6500<p.x<1500 and 37300<p.y<45000):continue
 if not isinstance(a,unreal.StaticMeshActor):continue
 c=a.static_mesh_component
 if not c.static_mesh:continue
 records.append({'label':a.get_actor_label(),'transform':a.get_actor_transform(),'mesh':c.static_mesh.get_path_name(),'materials':[m.get_path_name() if m else None for m in c.get_materials()],'collision':c.get_collision_enabled()})
if len(records)<100:raise RuntimeError('Source hotel selection unexpectedly small: '+str(len(records)))
world=unreal.EditorLoadingAndSavingUtils.load_map(target)
for a in list(AS.get_all_level_actors()):
 if tag in [str(t) for t in a.tags]:AS.destroy_actor(a)
for row in records:
 t=row['transform'];p=t.translation;q=p-unreal.Vector(-2200,40000,115)
 # Rotate the existing frontage toward the lodge spur; retain the authored form.
 location=unreal.Vector(23500-q.y,32600+q.x,q.z);rotation=t.rotation.rotator();rotation.yaw+=90
 a=AS.spawn_actor_from_class(unreal.StaticMeshActor,location,rotation);a.set_actor_scale3d(t.scale3d);a.set_actor_label('Riverside Hotel / '+row['label']);a.tags=[unreal.Name(tag)];a.set_folder_path('Region/Existing Riverside Hotel');c=a.static_mesh_component;c.set_static_mesh(unreal.load_asset(row['mesh']))
 for i,m in enumerate(row['materials']):
  if m:c.set_material(i,unreal.load_asset(m))
 c.set_collision_enabled(row["collision"]);c.set_editor_property('ld_max_draw_distance',65000.)
unreal.EditorLoadingAndSavingUtils.save_map(world,target)
(root/'Saved/ExistingSecondHotelRecovery.json').write_text(json.dumps({'source':source,'actors':len(records),'preserved':'existing meshes, material assignments, proportions and room layout','newLocation':[23500,32600,0]},indent=2));print('EXISTING_HOTEL_RECOVERED',len(records))
