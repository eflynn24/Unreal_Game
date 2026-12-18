import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir());AT=unreal.AssetToolsHelpers.get_asset_tools();ML=unreal.MaterialEditingLibrary;lib=unreal.EditorAssetLibrary
for name in ['AgedBrick','AgedBrickNormal']:
 t=unreal.AssetImportTask();t.filename=str(root/'Saved/WorldSource'/(name+'.png'));t.destination_path='/Game/Evergreen/World/Textures';t.destination_name='T_'+name;t.automated=True;t.save=True;t.factory=unreal.TextureFactory();t.replace_existing=True;AT.import_asset_tasks([t])
for name in ['AgedBrick','AgedBrickNormal']:
 if not unreal.EditorAssetLibrary.does_asset_exist('/Game/Evergreen/World/Textures/T_'+name):raise RuntimeError('Brick texture import failed: '+name)
m=unreal.load_asset('/Game/Evergreen/World/Materials/M_AgedBrick');ML.delete_all_material_expressions(m)
for i,(name,prop) in enumerate([('AgedBrick',unreal.MaterialProperty.MP_BASE_COLOR),('AgedBrickNormal',unreal.MaterialProperty.MP_NORMAL)]):
 node=ML.create_material_expression(m,unreal.MaterialExpressionTextureSample,-300,i*220);node.texture=unreal.load_asset('/Game/Evergreen/World/Textures/T_'+name)
 if i:node.sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
 ML.connect_material_property(node,'RGB',prop)
r=ML.create_material_expression(m,unreal.MaterialExpressionConstant,-200,450);r.r=.85;ML.connect_material_property(r,'',unreal.MaterialProperty.MP_ROUGHNESS);ML.recompile_material(m);lib.save_loaded_asset(m)
