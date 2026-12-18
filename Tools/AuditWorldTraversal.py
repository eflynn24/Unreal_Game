import unreal,json
from pathlib import Path
world=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');rows=[];AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in AS.get_all_level_actors():
 label=a.get_actor_label();p=a.get_actor_location()
 if isinstance(a,unreal.StaticMeshActor):
  c=a.static_mesh_component;m=c.static_mesh
  if not m:continue
  name=m.get_path_name()
  if 'EvergreenRoadSurfaceRepair' in map(str,a.tags):continue
  if any(k in (name+' '+label).lower() for k in ['road','asphalt','terrain','drive','street','landscape']) or a.get_name()=='StaticMeshActor_1569':
   b=m.get_editor_property('body_setup');rows.append(dict(name=a.get_name(),label=label,mesh=name,pos=[p.x,p.y,p.z],transform=str(a.get_actor_transform()),bounds=str(a.get_actor_bounds(False)),collision=str(c.get_collision_enabled()),profile=str(c.get_collision_profile_name()),trace=str(b.get_editor_property('collision_trace_flag')) if b else None,scale=str(a.get_actor_scale3d())))
 elif 'Vehicle' in a.get_class().get_name() or isinstance(a,unreal.LandscapeProxy):
  rows.append(dict(name=a.get_name(),label=label,cls=a.get_class().get_name(),pos=[p.x,p.y,p.z],components=[dict(name=c.get_name(),collision=str(c.get_collision_enabled()),profile=str(c.get_collision_profile_name())) for c in a.get_components_by_class(unreal.PrimitiveComponent)]))
Path(unreal.Paths.project_dir(),'Saved/TraversalAudit.json').write_text(json.dumps(rows,indent=2))
