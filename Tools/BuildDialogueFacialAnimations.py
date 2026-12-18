"""Solve exact dialogue SoundWaves with Epic MetaHuman Animator's offline audio pipeline."""
import unreal,sys,json
from pathlib import Path
root=Path(unreal.Paths.project_dir())
sys.path.insert(0,r'C:/Program Files/Epic Games/UE_5.8/Engine/Plugins/MetaHuman/MetaHumanAnimator/Content/Python')
from process_audio_performance import create_performance_asset
from process_performance import process_shot
from export_performance import run_anim_sequence_export
report=[]
for file in sorted((root/'Content/Evergreen/Narrative/Audio').glob('SW_*.uasset')):
    name=file.stem[3:]
    if name.startswith(('Radio','Opening')) or name in {'MotelFolkRadio','ReceptionPiano','EveningUnderscore','LateNightUnderscore','ForestDay','ForestNight','GuestRoomTone','LedgerClue','EveningRain','VehicleEngine','Footstep','DoorLatch','TelephoneRing'}:continue
    target='/Game/Evergreen/Narrative/Facial/AN_'+name
    if unreal.EditorAssetLibrary.does_asset_exist(target):continue
    performance=create_performance_asset('/Game/Evergreen/Narrative/Audio/SW_'+name,'/Game/Evergreen/Narrative/Performances',mood='Neutral',head_movement_mode='ControlRig')
    process_shot(performance)
    result=run_anim_sequence_export(performance,'/Game/Evergreen/Narrative/Facial','AN_'+name)
    if not result:raise RuntimeError('Facial solve/export failed for '+name)
    unreal.EditorAssetLibrary.save_loaded_asset(performance)
    unreal.EditorAssetLibrary.save_loaded_asset(result)
    report.append({'sound':name,'animation':target})
    (root/'Saved/FacialAnimationBuild.json').write_text(json.dumps(report,indent=2))
print('FACIAL_PERFORMANCES_BUILT',len(report))
