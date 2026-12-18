import unreal,json
from pathlib import Path
asset=unreal.load_asset('/Game/EditableCharacters/MHC_Claire');i=asset.internal_collection.default_instance
r={'methods':[x for x in dir(i) if 'select' in x or 'slot' in x]}
for p in ['slot_selections','selections']:
 try:r[p]=str(i.get_editor_property(p))[:4000]
 except Exception as e:r[p]=str(e)
Path(unreal.Paths.project_saved_dir(),'TownWardrobeSelection.json').write_text(json.dumps(r,indent=2))
