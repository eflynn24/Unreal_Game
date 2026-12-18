"""Inspect actual assembled components, materials and available hair card LODs."""
import unreal,json,traceback
from pathlib import Path
out=Path(unreal.Paths.project_saved_dir())/'MetaHumanRenderingAudit.json'
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
report=[]
def prop(o,k):
 try:return str(o.get_editor_property(k))
 except Exception as e:return str(e)
for name in ['Ellie','Dean','Kellan','Hannah','Evelyn','Claire']:
 row={'name':name,'meshes':[],'grooms':[]}
 cls=unreal.load_class(None,f'/Game/MetaHumans/{name}/BP_{name}.BP_{name}_C')
 if not cls:row['error']='Blueprint missing';report.append(row);continue
 a=actors.spawn_actor_from_class(cls,unreal.Vector(10000,10000,5000))
 for c in a.get_components_by_class(unreal.SkeletalMeshComponent):
  mesh=c.get_skeletal_mesh_asset()
  row['meshes'].append({'component':c.get_name(),'mesh':str(mesh),'hidden':prop(c,'hidden_in_game'),'materials':[str(c.get_material(n)) for n in range(c.get_num_materials())]})
 for c in a.get_components_by_class(unreal.GroomComponent):
  g=c.get_editor_property('groom_asset')
  row['grooms'].append({'component':c.get_name(),'asset':str(g),'binding':prop(c,'binding_asset'),'cards':prop(c,'use_cards'),'visible':prop(c,'visible'),'assetProperties':{k:prop(g,k) for k in ['lod_settings','hair_groups_cards','hair_groups_rendering']} if g else {}})
 actors.destroy_actor(a);report.append(row)
out.write_text(json.dumps(report,indent=2));print('METAHUMAN_RENDER_AUDIT',out)
