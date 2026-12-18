import unreal,json
from pathlib import Path
r=[]
for name in ['Evelyn','Claire']:
 for data in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_path('/Game/MetaHumans/'+name+'/Clothing',recursive=True):
  if str(data.asset_class_path.asset_name)=='MaterialInstanceConstant':
   a=data.get_asset();r.append({'asset':a.get_path_name(),'vectors':[{str(p):str(unreal.MaterialEditingLibrary.get_material_instance_vector_parameter_value(a,p))} for p in unreal.MaterialEditingLibrary.get_vector_parameter_names(a)]})
Path(unreal.Paths.project_saved_dir(),'DinerWardrobeInspection.json').write_text(json.dumps(r,indent=2))
