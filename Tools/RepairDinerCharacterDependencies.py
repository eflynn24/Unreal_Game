"""Restore omitted shared assembled MetaHuman dependencies from the installed engine.
Keep the user's Evelyn/Claire faces and hair; do not substitute other characters.
"""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());E=unreal.EditorAssetLibrary;registry=unreal.AssetRegistryHelpers.get_asset_registry();options=unreal.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
queue=[str(a.package_name) for folder in ['/Game/MetaHumans/Evelyn','/Game/MetaHumans/Claire'] for a in registry.get_assets_by_path(folder,recursive=True)];seen=set();restored=[];missing=[]
# The assembled copies intentionally reference /Game/MetaHumans/Common. Engine
# MetaHumanCharacter content supplies the original matching material/LOD/groom assets.
while queue:
 p=queue.pop()
 if p in seen:continue
 seen.add(p)
 for dep in registry.get_dependencies(p,options):
  dep=str(dep)
  if not dep.startswith('/Game/MetaHumans/Common/'):continue
  if E.does_asset_exist(dep):queue.append(dep);continue
  src='/MetaHumanCharacter/'+dep[len('/Game/MetaHumans/Common/'):]
  registry.scan_paths_synchronous([src.rsplit('/',1)[0]],force_rescan=True)
  source_asset=unreal.load_asset(src)
  if not source_asset:missing.append({'required':dep,'source':src});continue
  a=E.duplicate_asset(src,dep)
  if not a:raise RuntimeError('Cannot restore '+dep)
  E.save_loaded_asset(a);restored.append(dep);queue.append(dep)
(root/'Saved/DinerCharacterDependencyRepair.json').write_text(json.dumps({'restored':restored,'unresolved':missing,'checkedPackages':len(seen)},indent=2))
if missing:raise RuntimeError('Unresolved character dependencies: '+str(missing[:8]))
print('DINER_CHARACTER_DEPENDENCIES_RESTORED',len(restored))
