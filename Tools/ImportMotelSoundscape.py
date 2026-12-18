import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());src=root/'Content/Evergreen/Narrative/SourceAudio/Soundscape'
for file in src.glob('*.wav'):
 task=unreal.AssetImportTask();task.filename=str(file);task.destination_path='/Game/Evergreen/Narrative/Audio';task.destination_name='SW_'+file.stem;task.automated=True;task.replace_existing=True;task.save=True
 unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
 for path in task.imported_object_paths:
  sound=unreal.load_asset(path);sound.set_editor_property('looping',file.stem not in {'LedgerClue','Footstep','DoorLatch'});sound.set_editor_property('virtualization_mode',unreal.VirtualizationMode.PLAY_WHEN_SILENT);unreal.EditorAssetLibrary.save_loaded_asset(sound)
