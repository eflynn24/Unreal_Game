import unreal,json,sys
from pathlib import Path
root=Path(unreal.Paths.project_dir())
lines=json.loads((root/'Content/Evergreen/Narrative/CommunityDialogue.json').read_text())
for entry in lines:
    task=unreal.AssetImportTask();task.filename=str(root/'Content/Evergreen/Narrative/SourceAudio'/(entry['id']+'.wav'))
    task.destination_path='/Game/Evergreen/Narrative/Audio';task.destination_name='SW_'+entry['id'];task.automated=True;task.save=True
    task.replace_existing=False
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
print('COMMUNITY_DIALOGUE_IMPORTED',len(lines))
# Use Epic's installed audio-performance tools; final animations are derived
# from these exact SoundWaves, never from audition timings or text estimates.
plugin=Path(r'C:/Program Files/Epic Games/UE_5.8/Engine/Plugins/MetaHuman/MetaHumanAnimator/Content/Python')
sys.path.insert(0,str(plugin))
from process_audio_performance import create_performance_asset
from process_performance import process_shot
from export_performance import run_anim_sequence_export
# First solve one short finalized line before processing the rest of the batch.
name='Maya_new_owner'
performance=create_performance_asset('/Game/Evergreen/Narrative/Audio/SW_'+name,'/Game/Evergreen/Narrative/Performances',mood='Neutral',head_movement_mode='ControlRig')
process_shot(performance)
result=run_anim_sequence_export(performance,'/Game/Evergreen/Narrative/Facial','AN_'+name)
if not result:raise RuntimeError('MetaHuman audio solve/export did not produce a facial animation')
unreal.EditorAssetLibrary.save_loaded_asset(performance)
unreal.EditorAssetLibrary.save_loaded_asset(result)
