import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);E=unreal.EditorAssetLibrary;world=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel')
t=unreal.AssetImportTask();t.filename=str(root/'Saved/DinerSource/EvelynCentreTable.fbx');t.destination_path='/Game/Evergreen/Diner/Meshes';t.destination_name='SM_EvelynCentreTable';t.automated=True;t.save=True;t.replace_existing=True
opts=unreal.FbxImportUI();opts.import_materials=False;opts.import_textures=False;opts.import_as_skeletal=False;opts.static_mesh_import_data.combine_meshes=True;t.options=opts;unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]);mesh=unreal.load_asset('/Game/Evergreen/Diner/Meshes/SM_EvelynCentreTable')
custom={'RedVinyl':'M_BurgundyVinyl','RedTrim':'M_PaintedRedTrim','Chrome':'M_BrushedChrome','Amber':'M_AmberGlass'}
slots=list(mesh.static_materials)
for i,s in enumerate(slots):
 n=str(s.material_slot_name);m=unreal.load_asset('/Game/Evergreen/Diner/Materials/'+custom[n]) if n in custom else unreal.load_asset('/Game/Evergreen/Reception/Materials/MI_'+n)
 if not m:raise RuntimeError('Table material missing '+n)
 s.material_interface=m;slots[i]=s
mesh.set_editor_property('static_materials',slots);b=mesh.get_editor_property('body_setup');b.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE);b.set_editor_property('double_sided_geometry',True);E.save_loaded_asset(mesh)
for a in list(AS.get_all_level_actors()):
 if 'EvergreenDinerCentreTables' in map(str,a.tags):AS.destroy_actor(a)
for x in [-260,260]:
 a=AS.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(108000+x,-68400,0));a.set_actor_label('Evelyns Diner / centre dining table');a.tags=[unreal.Name('EvergreenDinerCentreTables')];a.set_folder_path('Region/Evelyns Diner');a.static_mesh_component.set_static_mesh(mesh);a.static_mesh_component.set_collision_profile_name('BlockAll');a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS);a.static_mesh_component.set_editor_property('can_ever_affect_navigation',True)
# Matte, warm ceiling retains the existing timber texture without mirror highlights.
path='/Game/Evergreen/Diner/Materials/MI_CeilingTimber';m=unreal.load_asset(path) if E.does_asset_exist(path) else E.duplicate_asset('/Game/Evergreen/Reception/Materials/MI_Walnut',path)
unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(m,'Roughness',.92);unreal.MaterialEditingLibrary.set_material_instance_scalar_parameter_value(m,'Metallic',0);unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(m,'Tint',unreal.LinearColor(.28,.18,.10,1));E.save_loaded_asset(m)
for a in AS.get_all_level_actors():
 if a.get_actor_label()=='Evelyns Diner / warm wood ceiling':a.static_mesh_component.set_material(0,m)
if not unreal.EvergreenMigrationEditorLibrary.build_regional_navigation():raise RuntimeError('Diner table navigation failed')
if not unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Evergreen/Maps/DesertLantern_Motel'):raise RuntimeError('Map save failed')
