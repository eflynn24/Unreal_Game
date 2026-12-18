import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());a=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel')
report={'actors':[],'car':[]}
for actor in a.get_all_level_actors():
 if actor.actor_has_tag('EvergreenVehicle=Player'):
  for c in actor.get_components_by_class(unreal.MeshComponent):
   mesh=c.get_skeletal_mesh_asset() if isinstance(c,unreal.SkeletalMeshComponent) else c.static_mesh if isinstance(c,unreal.StaticMeshComponent) else None
   report['car'].append({'mesh':mesh.get_path_name() if mesh else None,'bounds':str(c.get_local_bounds()) if hasattr(c,'get_local_bounds') else ''})
   for i in range(c.get_num_materials()):
    m=c.get_material(i)
    if not m:continue
    entry={'slot':i,'material':m.get_path_name()}
    try:entry['scalars']=[str(n) for n in unreal.MaterialEditingLibrary.get_scalar_parameter_names(m)];entry['vectors']=[str(n) for n in unreal.MaterialEditingLibrary.get_vector_parameter_names(m)]
    except Exception as e:entry['error']=str(e)
    report['car'].append(entry)
 loc=actor.get_actor_location()
 if abs(loc.x)>40000 or abs(loc.y)>40000 or 'telephone' in actor.get_actor_label().lower() or 'hotel' in actor.get_actor_label().lower():report['actors'].append({'label':actor.get_actor_label(),'position':[loc.x,loc.y,loc.z]})
(root/'Saved/RegionAssetInspection.json').write_text(json.dumps(report,indent=2))
