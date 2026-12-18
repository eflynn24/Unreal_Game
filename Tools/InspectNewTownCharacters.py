import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);report=[]
unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel')
for name in ['Claire','Evelyn']:
 bp=unreal.load_class(None,'/Game/MetaHumans/'+name+'/BP_'+name+'.BP_'+name+'_C')
 if not bp:raise RuntimeError('Missing assembled '+name)
 a=AS.spawn_actor_from_class(bp,unreal.Vector(10000,10000,5000));row={'name':name,'components':[]}
 try:
  for c in a.get_components_by_class(unreal.SkeletalMeshComponent):
   m=c.get_skeletal_mesh_asset();row['components'].append({'component':c.get_name(),'mesh':m.get_path_name() if m else None,'skeleton':m.skeleton.get_path_name() if m else None})
  required='/Game/MetaHumans/'+name+'/Face/Baked/T_EyeIrisL_N'
  row['bakedFace']=unreal.EditorAssetLibrary.does_asset_exist(required)
 finally:AS.destroy_actor(a)
 report.append(row)
(root/'Saved/TownCharacterValidation.json').write_text(json.dumps(report,indent=2));print('TOWN_CHARACTER_ASSETS',report)
