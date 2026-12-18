"""Reuse the project's original GLB radio/crate assets and keep reception intact."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());source=root/'Saved/RefinementImport';lib=unreal.MaterialEditingLibrary
for name in ['Crate','ClockRadio']:
 task=unreal.AssetImportTask();task.filename=str(source/('SM_'+name+'.fbx'));task.destination_path='/Game/Evergreen/Motel/Meshes';task.destination_name='SM_'+name;task.automated=True;task.save=True
 options=unreal.FbxImportUI();options.import_mesh=True;options.import_as_skeletal=False;options.import_materials=False;options.import_textures=False;options.static_mesh_import_data.combine_meshes=True;task.options=options
 unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
 for typ in ['Albedo','Normal','Surface']:
  t=unreal.AssetImportTask();t.filename=str(source/(name+'_'+typ+'.jpg'));t.destination_path='/Game/Evergreen/Motel/Textures';t.destination_name='T_'+name+typ;t.automated=True;t.save=True;unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
 matpath='/Game/Evergreen/Motel/Materials/M_'+name
 mat=unreal.load_asset(matpath) if unreal.EditorAssetLibrary.does_asset_exist(matpath) else unreal.AssetToolsHelpers.get_asset_tools().create_asset('M_'+name,'/Game/Evergreen/Motel/Materials',unreal.Material,unreal.MaterialFactoryNew())
 lib.delete_all_material_expressions(mat)
 for i,(typ,prop) in enumerate([('Albedo',unreal.MaterialProperty.MP_BASE_COLOR),('Normal',unreal.MaterialProperty.MP_NORMAL)]):
  node=lib.create_material_expression(mat,unreal.MaterialExpressionTextureSample,-400,i*200);node.texture=unreal.load_asset('/Game/Evergreen/Motel/Textures/T_'+name+typ)
  if typ=='Normal':node.sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
  lib.connect_material_property(node,'RGB',prop)
 rough=lib.create_material_expression(mat,unreal.MaterialExpressionConstant,-200,400);rough.r=.7;lib.connect_material_property(rough,'',unreal.MaterialProperty.MP_ROUGHNESS);lib.recompile_material(mat);unreal.EditorAssetLibrary.save_loaded_asset(mat)
 mesh=unreal.load_asset('/Game/Evergreen/Motel/Meshes/SM_'+name)
 for i in range(len(mesh.static_materials)):mesh.set_material(i,mat)
 unreal.EditorAssetLibrary.save_loaded_asset(mesh)
w=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def prop(label,mesh,xyz,yaw=0,scale=1):
 existing=next((a for a in actors.get_all_level_actors() if a.get_actor_label()==label),None)
 a=existing or actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*xyz));a.set_actor_label(label);a.set_actor_location(unreal.Vector(*xyz),False,False);a.set_actor_rotation(unreal.Rotator(0,yaw,0),False);a.set_actor_scale3d(unreal.Vector(scale,scale,scale));a.static_mesh_component.set_static_mesh(unreal.load_asset(mesh));a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION);a.static_mesh_component.set_editor_property('can_ever_affect_navigation',False);return a
prop('Reception local radio','/Game/Evergreen/Motel/Meshes/SM_ClockRadio',(382,-112,110),160)
prop('Box of relative belongings','/Game/Evergreen/Motel/Meshes/SM_Crate',(581,-562,79),0,.8)
prop('Unfamiliar financial ledger','/Game/Evergreen/Reception/Meshes/SM_RegistrationLedger',(515,-560,80),-12,.65)
existing=next((a for a in actors.get_all_level_actors() if a.get_actor_label()=='Relative belongings interaction'),None)
a=existing or actors.spawn_actor_from_class(unreal.TargetPoint,unreal.Vector(581,-562,96));a.set_actor_label('Relative belongings interaction');a.tags=[unreal.Name('EvergreenInteractable=RelativeBelongings')]
unreal.EvergreenMigrationEditorLibrary.build_motel_navigation();unreal.EditorLoadingAndSavingUtils.save_map(w,'/Game/Evergreen/Maps/DesertLantern_Motel')
(root/'Evidence/Refinement/ImmersionAssetSources.json').write_text(json.dumps({'Crate':'Original project Reconstruction/Models/Crate.glb','ClockRadio':'Original project Reconstruction/Models/ClockRadio.glb','soundscape':'Original deterministic composition/synthesis; SourceAudio/Soundscape/manifest.json'},indent=2))
