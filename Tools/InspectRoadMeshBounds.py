import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());rows=[]
for n in ['RegionalAsphalt','DinerShell']:
 m=unreal.load_asset('/Game/Evergreen/World/Meshes/SM_'+n);rows.append([n,str(m.get_bounding_box())])
(root/'Saved/RoadMeshBounds.json').write_text(json.dumps(rows,indent=2))
