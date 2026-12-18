"""Import the original suitcase and build pedestrian navigation in the existing motel."""
import unreal,json,shutil
from pathlib import Path
root=Path(unreal.Paths.project_dir())
backup=root/'Saved/Backups/Refinement-20261215';backup.mkdir(parents=True,exist_ok=True)
mapfile=root/'Content/Evergreen/Maps/DesertLantern_Motel.umap'
if not (backup/mapfile.name).exists():shutil.copy2(mapfile,backup/mapfile.name)
task=unreal.AssetImportTask();task.filename=str(root/'Saved/RefinementImport/SM_GuestSuitcase.fbx')
task.destination_path='/Game/Evergreen/Motel/Meshes';task.destination_name='SM_GuestSuitcase';task.automated=True;task.save=True;task.replace_existing=False
options=unreal.FbxImportUI();options.import_mesh=True;options.import_as_skeletal=False;options.import_animations=False;options.import_materials=True;options.import_textures=True
options.static_mesh_import_data.combine_meshes=True
options.static_mesh_import_data.auto_generate_collision=True
task.options=options
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
asset=unreal.load_asset('/Game/Evergreen/Motel/Meshes/SM_GuestSuitcase')
if not asset:raise RuntimeError('Original suitcase failed to import')
w=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel')
if not unreal.EvergreenMigrationEditorLibrary.build_motel_navigation():raise RuntimeError('Pedestrian navigation build failed')
if not unreal.EditorLoadingAndSavingUtils.save_map(w,'/Game/Evergreen/Maps/DesertLantern_Motel'):raise RuntimeError('Map save failed')
print('REFINEMENT_ASSETS_OK',asset.get_path_name())
