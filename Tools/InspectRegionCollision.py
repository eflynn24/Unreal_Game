import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');rows=[]
for a in AS.get_all_level_actors():
 if a.get_actor_label() in ["Evelyn's Diner",'RegionalAsphalt','RegionalTerrain']:
  c=a.static_mesh_component;rows.append({'label':a.get_actor_label(),'bounds':str(a.get_actor_bounds(False)),'trace':str(c.static_mesh.get_editor_property('body_setup').get_editor_property('collision_trace_flag'))})
(root/'Saved/RegionCollisionInspection.json').write_text(json.dumps(rows,indent=2))
