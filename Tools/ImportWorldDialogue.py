import unreal,runpy,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());source=root/'Content/Evergreen/Narrative/SourceAudio';tasks=[]
for path in list(source.glob('World_*.wav'))+[source/'TelephoneRing.wav']:
 if not path.exists():raise RuntimeError('Dialogue generation incomplete: '+str(path))
 t=unreal.AssetImportTask();t.filename=str(path);t.destination_path='/Game/Evergreen/Narrative/Audio';t.destination_name='SW_'+path.stem;t.automated=True;t.replace_existing=True;t.save=True;tasks.append(t)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
runpy.run_path(str(root/'Tools/BuildDialogueFacialAnimations.py'))
print('WORLD_DIALOGUE_IMPORTED',len(tasks))
