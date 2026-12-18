import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());sub=unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem);rows=[]
for name in ['Grace','Celeste','Etta','Vivian','Ada','Lani']:
 p='/MetaHumanCharacter/Optional/Presets/'+name;asset=unreal.load_asset(p)
 row={'name':name,'exists':bool(asset)}
 if asset:
  row['class']=asset.get_class().get_name()
  for prop in ['body_type','skin_settings','body_measurements','face_evaluation_settings','internal_collection','is_preset']:
   try:row[prop]=str(asset.get_editor_property(prop))[:1500]
   except Exception:pass
  row['canBuild']=sub.can_build_meta_human(asset,False)
 rows.append(row)
(root/'Saved/TownMetaHumanPresets.json').write_text(json.dumps(rows,indent=2));print('PRESET_INSPECTION',rows)
