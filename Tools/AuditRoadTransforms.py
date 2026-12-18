import unreal,json
from pathlib import Path
unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel')
a=[]
for x in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
 if x.get_actor_label() in ['RegionalAsphalt','RegionalTerrain',"Evelyn's Diner"] or x.get_name() in ['StaticMeshActor_1685','StaticMeshActor_1586','StaticMeshActor_1589','StaticMeshActor_1600','StaticMeshActor_1679','StaticMeshActor_5134','StaticMeshActor_5139']:
  a.append(dict(name=x.get_name(),label=x.get_actor_label(),transform=str(x.get_actor_transform()),bounds=str(x.get_actor_bounds(False)),mesh=str(x.static_mesh_component.static_mesh.get_bounding_box()) if isinstance(x,unreal.StaticMeshActor) else ''))
Path(unreal.Paths.project_dir(),'Saved/RoadTransforms.json').write_text(json.dumps(a,indent=2))
