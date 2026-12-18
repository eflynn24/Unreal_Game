"""Create distinct MetaHuman identities from installed Epic presets, rig and assemble.
Uses Epic's supported Creator subsystem and original synthetic voice profiles.
"""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());sub=unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem);tools=unreal.AssetToolsHelpers.get_asset_tools();lib=unreal.EditorAssetLibrary
report=[]
for name,preset in [('Claire','Grace'),('Evelyn','Etta')]:
 path='/Game/EditableCharacters/MHC_'+name
 asset=unreal.load_asset(path)
 if not asset:asset=tools.duplicate_asset('MHC_'+name,'/Game/EditableCharacters',unreal.load_asset('/MetaHumanCharacter/Optional/Presets/'+preset))
 if not asset:raise RuntimeError('Could not create '+name)
 lib.save_loaded_asset(asset)
 row={'name':name,'preset':preset,'asset':path,'status':'created'};report.append(row);(root/'Saved/TownMetaHumanAssembly.json').write_text(json.dumps(report,indent=2))
 if not sub.try_add_object_to_edit(asset):raise RuntimeError('Could not register '+name+' for editing')
 params=unreal.MetaHumanCharacterAutoRiggingRequestParams();params.blocking=True;params.report_progress=False;params.rig_type=unreal.MetaHumanRigType.JOINTS_AND_BLEND_SHAPES
 sub.request_auto_rigging(asset,params)
 lib.save_loaded_asset(asset)
 row['status']='rig_requested';(root/'Saved/TownMetaHumanAssembly.json').write_text(json.dumps(report,indent=2))
 if not sub.can_build_meta_human(asset,True):
  texture=unreal.MetaHumanCharacterTextureRequestParams();texture.blocking=True;texture.report_progress=False;sub.request_texture_sources(asset,texture);lib.save_loaded_asset(asset)
 if not sub.can_build_meta_human(asset,True):
  row['status']='needs_cloud_rig_or_textures';(root/'Saved/TownMetaHumanAssembly.json').write_text(json.dumps(report,indent=2));sub.remove_object_to_edit(asset);continue
 build=unreal.MetaHumanCharacterEditorBuildParameters();build.set_editor_properties({'pipeline_type':unreal.MetaHumanDefaultPipelineType.OPTIMIZED,'pipeline_quality':unreal.MetaHumanQualityLevel.MEDIUM,'animation_system_name':unreal.Name('AnimBP'),'absolute_build_path':'/Game/MetaHumans','name_override':name,'common_folder_path':'/Game/MetaHumans/Common'})
 sub.build_meta_human(asset,build);lib.save_directory('/Game/MetaHumans/'+name,True,True);lib.save_loaded_asset(asset)
 bp=unreal.load_asset('/Game/MetaHumans/'+name+'/BP_'+name);row['status']='assembled' if bp else 'assembly_failed';(root/'Saved/TownMetaHumanAssembly.json').write_text(json.dumps(report,indent=2));sub.remove_object_to_edit(asset)
print('TOWN_METAHUMANS',report)
