import unreal,json
from pathlib import Path
r={}
for n in ['MetaHumanRigType','MetaHumanCharacterEditorSubsystem','MetaHumanCharacterAutoRiggingRequestParams','MetaHumanQualityLevel']:
 c=getattr(unreal,n);r[n]=[x for x in dir(c) if not x.startswith('_')]
Path(unreal.Paths.project_saved_dir(),'MetaHumanRuntimeAPI.json').write_text(json.dumps(r,indent=2))
