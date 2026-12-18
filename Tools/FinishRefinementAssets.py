import unreal,shutil
from pathlib import Path
root=Path(unreal.Paths.project_dir())
source=root/'Saved/RefinementImport'
for name,sourcefile in [('T_GuestSuitcaseAlbedo','Suitcase_Albedo.jpg'),('T_GuestSuitcaseNormal','Suitcase_Normal.jpg'),('T_GuestSuitcaseSurface','Suitcase_Surface.jpg')]:
    task=unreal.AssetImportTask();task.filename=str(source/sourcefile);task.destination_path='/Game/Evergreen/Motel/Textures';task.destination_name=name;task.automated=True;task.save=True
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
matpath='/Game/Evergreen/Motel/Materials/M_GuestSuitcase'
mat=unreal.load_asset(matpath) if unreal.EditorAssetLibrary.does_asset_exist(matpath) else unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_GuestSuitcase','/Game/Evergreen/Motel/Materials',unreal.Material,unreal.MaterialFactoryNew())
lib=unreal.MaterialEditingLibrary
lib.delete_all_material_expressions(mat)
for i,(name,prop) in enumerate([('Albedo',unreal.MaterialProperty.MP_BASE_COLOR),('Normal',unreal.MaterialProperty.MP_NORMAL)]):
    tex=unreal.load_asset('/Game/Evergreen/Motel/Textures/T_GuestSuitcase'+name)
    node=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-400,i*200)
    node.texture=tex
    if name=='Normal':node.sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    lib.connect_material_property(node,'RGB',prop)
rough=lib.create_material_expression(mat,unreal.MaterialExpressionConstant,-200,400);rough.r=.76
lib.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS)
lib.recompile_material(mat)
unreal.EditorAssetLibrary.save_loaded_asset(mat)
mesh=unreal.load_asset('/Game/Evergreen/Motel/Meshes/SM_GuestSuitcase')
for i in range(len(mesh.static_materials)):mesh.set_material(i,mat)
unreal.EditorAssetLibrary.save_loaded_asset(mesh)
task=unreal.AssetImportTask();task.filename=str(source/'EveningRain.wav');task.destination_path='/Game/Evergreen/Narrative/Audio';task.destination_name='SW_EveningRain';task.automated=True;task.save=True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
rain=unreal.load_asset('/Game/Evergreen/Narrative/Audio/SW_EveningRain');rain.set_editor_property('looping',True);unreal.EditorAssetLibrary.save_loaded_asset(rain)
w=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel')
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    if a.get_components_by_class(unreal.LightComponent) and any(x in a.get_actor_label().lower() for x in ['entry lantern','porch','exterior','parking']):
        tags=list(a.tags);tags.append(unreal.Name('EvergreenEveningExteriorLight'));a.tags=tags
unreal.EditorLoadingAndSavingUtils.save_map(w,'/Game/Evergreen/Maps/DesertLantern_Motel')
