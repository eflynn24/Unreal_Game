import unreal,json
from pathlib import Path
E=unreal.EditorAssetLibrary;A=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);r=[]
def p(o,k):
 try:return str(o.get_editor_property(k))
 except:return None
for name in ['Ellie','Evelyn','Claire']:
 a=A.spawn_actor_from_class(unreal.load_class(None,f'/Game/MetaHumans/{name}/BP_{name}.BP_{name}_C'),unreal.Vector(0,0,500))
 row={'name':name,'components':[],'bindings':[]}
 for c in a.get_components_by_class(unreal.SceneComponent):
  if isinstance(c,(unreal.GroomComponent,unreal.SkeletalMeshComponent)):
   row['components'].append({'name':c.get_name(),'parent':str(c.get_attach_parent()),'relative':str(c.get_relative_transform()),'world':str(c.get_world_transform())})
 for g in a.get_components_by_class(unreal.GroomComponent):
  b=g.get_editor_property('binding_asset');asset=g.get_editor_property('groom_asset')
  row['bindings'].append({'name':g.get_name(),'binding':str(b),'bindingProps':{k:p(b,k) for k in ['target_skeletal_mesh','source_skeletal_mesh','groom','groom_binding_type']} if b else {},'lods':str(asset.get_editor_property('hair_groups_lod')) if asset else None})
 A.destroy_actor(a);r.append(row)
Path(unreal.Paths.project_saved_dir(),'GroomBindingInspection.json').write_text(json.dumps(r,indent=2))
