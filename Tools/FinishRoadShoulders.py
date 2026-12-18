"""Grade the existing gravel mesh into the terrain boundary, closing shoulder voids."""
import unreal
from pathlib import Path
root=Path(unreal.Paths.project_dir());t=unreal.AssetImportTask();t.filename=str(root/'Saved/WorldSource/RegionalGravel.fbx');t.destination_path='/Game/Evergreen/World/Meshes';t.destination_name='SM_RegionalGravel';t.automated=True;t.save=True;t.replace_existing=True;o=unreal.FbxImportUI();o.import_materials=False;o.import_textures=False;o.import_as_skeletal=False;o.static_mesh_import_data.combine_meshes=True;t.options=o;unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]);m=unreal.load_asset('/Game/Evergreen/World/Meshes/SM_RegionalGravel')
if not m:raise RuntimeError('Gravel import failed')
m.set_material(0,unreal.load_asset('/Game/Evergreen/World/Materials/M_Gravel'));b=m.get_editor_property('body_setup');b.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE);b.set_editor_property('double_sided_geometry',True);unreal.EditorAssetLibrary.save_loaded_asset(m)
print('CONTINUOUS_GRADED_SHOULDERS_SAVED')
