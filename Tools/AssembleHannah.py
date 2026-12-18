"""Assemble the supplied Hannah Creator asset without changing her appearance."""
import pathlib, unreal
asset=unreal.load_asset('/Game/EditableCharacters/MHC_Hannah/MHC_Hannah')
if not asset:raise RuntimeError('The supplied MHC_Hannah asset did not load')
sub=unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
report=['ASSET '+asset.get_path_name(), 'CLASS '+asset.get_class().get_path_name()]
for prop in ['has_high_resolution_textures','rigging_state','name','body_type','face_state','assembly_settings']:
    try:report.append(prop+' '+str(asset.get_editor_property(prop)))
    except Exception as e:report.append(prop+' unavailable '+str(e))
try:
    result=sub.try_add_object_to_edit(asset)
    report.append('EDIT_REGISTER '+str(result))
    report.append('CAN_BUILD '+str(sub.can_build_meta_human(asset,True)))
    report.append('PARAMS '+str(unreal.MetaHumanCharacterEditorBuildParameters()))
    report.append('PIPELINE_ENUM '+str(dir(unreal.MetaHumanDefaultPipelineType)))
    report.append('QUALITY_ENUM '+str(dir(unreal.MetaHumanQualityLevel)))
except Exception as e:
    report.append('ERROR '+repr(e))
pathlib.Path(unreal.Paths.project_saved_dir(),'HannahAssemblyReadiness.txt').write_text('\n'.join(report))
unreal.log('Hannah readiness inspection complete')

if not sub.can_build_meta_human(asset,True):
    raise RuntimeError('Hannah requires MetaHuman Creator rig/texture preparation; see HannahAssemblyReadiness.txt')
params=unreal.MetaHumanCharacterEditorBuildParameters()
params.set_editor_properties({'pipeline_type':unreal.MetaHumanDefaultPipelineType.OPTIMIZED,
    'pipeline_quality':unreal.MetaHumanQualityLevel.HIGH,'animation_system_name':unreal.Name('AnimBP'),
    'absolute_build_path':'/Game/MetaHumans','name_override':'Hannah','common_folder_path':'/Game/MetaHumans/Common'})
sub.build_meta_human(asset,params)
unreal.EditorAssetLibrary.save_directory('/Game/MetaHumans/Hannah',True,True)
bp=unreal.load_asset('/Game/MetaHumans/Hannah/BP_Hannah')
if not bp:raise RuntimeError('Hannah assembly did not produce /Game/MetaHumans/Hannah/BP_Hannah')
for required in ['/Game/MetaHumans/Hannah/Face/Baked/T_EyeIrisL_N','/Game/MetaHumans/Hannah/T_PreBakedGroom_Color_LOD5to7']:
    if not unreal.EditorAssetLibrary.does_asset_exist(required):
        raise RuntimeError('Hannah assembly is incomplete: missing '+required)
report.append('ASSEMBLED '+bp.get_path_name())
pathlib.Path(unreal.Paths.project_saved_dir(),'HannahAssemblyReadiness.txt').write_text('\n'.join(report))
unreal.log('Hannah assembled with UE Optimized High: '+bp.get_path_name())
