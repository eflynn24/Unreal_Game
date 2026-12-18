"""Run in the rendered editor: Texture Graph baking needs a real RHI.
Original Grace/Etta preset assets stay unchanged. All edits live in /Game.
"""
import unreal,json,traceback
from pathlib import Path
root=Path(unreal.Paths.project_dir());elapsed=0;handle=None

def assemble():
 sub=unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem);lib=unreal.EditorAssetLibrary;report=[]
 for name,preset,hair,shirt in [('Claire','Grace','Hair_M_BobStraight',(.055,.13,.11)),('Evelyn','Etta','Hair_S_Pixie',(.28,.10,.065))]:
  asset=unreal.load_asset('/Game/EditableCharacters/MHC_'+name)
  if not asset or not sub.try_add_object_to_edit(asset):raise RuntimeError('Missing editable, rigged character '+name)
  if not sub.can_build_meta_human(asset,True):raise RuntimeError(name+' needs rig/texture preparation first')
  collection=sub.get_preview_collection(asset);keys={}
  for slot,path in [('Hair','/MetaHumanCharacter/Optional/Grooms/Bindings/Hair/WI_'+hair),('Outfits','/MetaHumanCharacter/Optional/Clothing/WI_DefaultGarment')]:
   wardrobe=unreal.load_asset(path)
   if not wardrobe:raise RuntimeError('Missing built-in wardrobe '+path)
   key=collection.try_add_item_from_wardrobe_item(slot,wardrobe);selection=unreal.MetaHumanPipelineSlotSelection(slot_name=slot,selected_item=key);collection.default_instance.set_single_slot_selection(slot,key);keys[slot]=key
  sub.on_edit_preview_collection(asset);sub.assemble_for_preview(asset)
  params_seen={}
  for slot,key in keys.items():
   parameters=collection.default_instance.get_instance_parameters(unreal.MetaHumanPaletteItemPath(item_key=key));params_seen[slot]=[str(p.name) for p in parameters]
   for p in parameters:
    n=str(p.name)
    if n=='PrimaryColorShirt':p.set_color(unreal.LinearColor(*shirt,1))
    if n=='PrimaryColorTrousers':p.set_color(unreal.LinearColor(.045,.055,.07,1))
    if n=='Melanin':p.set_float(.65 if name=='Claire' else .16)
    if 'grey' in n.lower() or 'gray' in n.lower() or n=='Whiteness':
     if p.type==unreal.MetaHumanCharacterInstanceParameterType.FLOAT:p.set_float(.05 if name=='Claire' else .65)
  sub.on_edit_preview_collection(asset);lib.save_loaded_asset(asset)
  build=unreal.MetaHumanCharacterEditorBuildParameters();build.set_editor_properties({'pipeline_type':unreal.MetaHumanDefaultPipelineType.OPTIMIZED,'pipeline_quality':unreal.MetaHumanQualityLevel.MEDIUM,'animation_system_name':unreal.Name('AnimBP'),'absolute_build_path':'/Game/MetaHumans','name_override':name,'common_folder_path':'/Game/MetaHumans/Common'})
  sub.build_meta_human(asset,build);lib.save_directory('/Game/MetaHumans/'+name,True,True);lib.save_loaded_asset(asset)
  required=['/Game/MetaHumans/'+name+'/BP_'+name,'/Game/MetaHumans/'+name+'/Face/Baked/T_EyeIrisL_N']
  missing=[p for p in required if not lib.does_asset_exist(p)]
  row={'name':name,'preset':preset,'hair':hair,'shirt':shirt,'quality':'Optimized Medium','missing':missing,'instanceParameters':params_seen,'status':'assembled' if not missing else 'incomplete'};report.append(row);(root/'Saved/TownMetaHumanAssembly.json').write_text(json.dumps(report,indent=2));sub.remove_object_to_edit(asset)
  if missing:raise RuntimeError('Assembly incomplete: '+str(missing))
 print('TOWN_METAHUMANS_VALIDATED',report)

def tick(dt):
 global elapsed,handle
 elapsed+=dt
 if elapsed<4:return
 unreal.unregister_slate_post_tick_callback(handle)
 try:assemble()
 except Exception:
  (root/'Saved/TownMetaHumanAssemblyError.txt').write_text(traceback.format_exc());unreal.log_error(traceback.format_exc())
 finally:unreal.SystemLibrary.quit_editor()
handle=unreal.register_slate_post_tick_callback(tick)
