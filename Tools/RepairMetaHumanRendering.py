"""Repair assembled diner groom selections and inspect card geometry before cooking."""
import unreal,json
from pathlib import Path
E=unreal.EditorAssetLibrary
sub=unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
lib=unreal.SubobjectDataBlueprintFunctionLibrary
report=[]
for name,hair in [('Evelyn','Hair_S_Pixie'),('Claire','Hair_M_BobStraight')]:
 bp=unreal.load_asset(f'/Game/MetaHumans/{name}/BP_{name}')
 row={'name':name,'changes':[],'grooms':[]}
 for handle in sub.k2_gather_subobject_data_for_blueprint(bp):
  obj=lib.get_object(sub.k2_find_subobject_data_from_handle(handle))
  if isinstance(obj,unreal.GroomComponent):
   if obj.get_name().split('_GEN_VARIABLE')[0]=='Hair':
    g=unreal.load_asset(f'/Game/MetaHumans/{name}/Grooms/{hair}')
    b=unreal.load_asset(f'/Game/MetaHumans/{name}/Grooms/{hair}_Binding')
    if not g or not b:raise RuntimeError('Missing matching hair/binding '+name)
    # Wait for binding build before editor validation can discard the reference.
    b.get_editor_property('group_infos')
    obj.set_groom_asset(g);obj.set_binding_asset(b)
    row['changes'].append('Restored selected hair and matching binding')
   g=obj.get_editor_property('groom_asset')
   if g:
    cards=g.get_editor_property('hair_groups_cards')
    obj.set_editor_property('use_cards',bool(cards))
    if obj.get_name().split('_GEN_VARIABLE')[0]=='Hair':obj.set_binding_asset(b)
    row['grooms'].append({'component':obj.get_name(),'asset':g.get_path_name(),'cards':[{'lod':x.get_editor_property('lod_index'),'mesh':str(x.get_editor_property('imported_mesh'))} for x in cards]})
 unreal.BlueprintEditorLibrary.compile_blueprint(bp);E.save_loaded_asset(bp,False)
 report.append(row)
Path(unreal.Paths.project_saved_dir(),'MetaHumanRenderingRepair.json').write_text(json.dumps(report,indent=2))
print('METAHUMAN_RENDERING_REPAIRED',report)
