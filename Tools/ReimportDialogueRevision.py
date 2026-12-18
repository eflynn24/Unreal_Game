"""Import the fixed-reference dialogue and radio mix into their existing SoundWave paths."""
import json, pathlib, unreal
root=pathlib.Path(unreal.Paths.project_dir())
manifest=json.loads((root/'Saved/DialogueRevision/manifest.json').read_text())
tasks=[]
for name,entry in manifest.items():
    source=root/'Content/Evergreen/Narrative/SourceAudio'/(name+'.wav')
    if name.startswith('Radio_sentence_') or not source.exists():continue
    task=unreal.AssetImportTask()
    task.set_editor_properties({'filename':str(source),'destination_path':'/Game/Evergreen/Narrative/Audio',
        'destination_name':'SW_'+name,'automated':True,'replace_existing':True,'replace_existing_settings':False,'save':True})
    tasks.append(task)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
report=[]
for task in tasks:
    name=task.get_editor_property('destination_name')[3:]
    path='/Game/Evergreen/Narrative/Audio/SW_'+name
    asset=unreal.load_asset(path)
    if not asset:raise RuntimeError('Missing imported dialogue '+path)
    duration=asset.get_editor_property('duration')
    if abs(duration-manifest[name]['seconds'])>.10:raise RuntimeError('Duration mismatch for '+name)
    unreal.EditorAssetLibrary.save_loaded_asset(asset,False)
    report.append('%s %.3fs'%(path,duration))
ambience=unreal.load_asset('/Game/Evergreen/Narrative/Audio/SW_OpeningVehicleAmbience')
if ambience:
    ambience.set_editor_property('looping',True)
    unreal.EditorAssetLibrary.save_loaded_asset(ambience,False)
registry_path=root/'Content/Evergreen/Narrative/VoiceRegistry.json'
registry=json.loads(registry_path.read_text())
registry['runtime']='Offline packaged WAVs; fixed synthetic speaker references; no runtime TTS service'
registry['characters']={role:{'model':'Qwen/Qwen3-TTS-12Hz-1.7B-Base','syntheticReference':'Saved/DialogueRevision/Reference_'+role+'.wav'}
    for role in ['Ellie','Guest','Radio']}
registry['characters']['Walter']={'model':'Qwen/Qwen3-TTS-12Hz-1.7B-Base','syntheticReference':'Saved/QwenWalter/Walter_family_history.wav'}
registry['dialogue']=[{'dialogueId':name,'spokenText':v.get('text',''),'audioAsset':'/Game/Evergreen/Narrative/Audio/SW_'+name,
    'durationSeconds':v['seconds'],'voiceIdentity':v.get('voice_identity','Radio'),'subtitleText':v.get('text','')}
    for name,v in manifest.items() if not name.startswith('Radio_sentence_')]
registry['radioMix']=manifest['RadioBroadcast']
registry_path.write_text(json.dumps(registry,indent=2))
(root/'Saved/DialogueRevisionImport.txt').write_text('\n'.join(report))
unreal.log('Fixed-reference dialogue and radio SoundWaves imported: %d'%len(tasks))
