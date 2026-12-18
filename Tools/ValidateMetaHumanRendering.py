"""Validate assembled cast references in a fresh editor process before packaging.
Gameplay screenshots remain necessary to verify animated placement and appearance.
"""
import unreal,json
from pathlib import Path
A=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);report=[];errors=[]
for name in ['Ellie','Dean','Kellan','Hannah','Evelyn','Claire']:
 cls=unreal.load_class(None,f'/Game/MetaHumans/{name}/BP_{name}.BP_{name}_C')
 if not cls:errors.append(name+': missing assembled Blueprint');continue
 a=A.spawn_actor_from_class(cls,unreal.Vector(10000,10000,5000));row={'name':name,'grooms':[]}
 try:
  meshes=a.get_components_by_class(unreal.SkeletalMeshComponent)
  face=next((c for c in meshes if c.get_name()=='Face'),None)
  body=next((c for c in meshes if c.get_name()=='Body'),None)
  if not face or not face.get_skeletal_mesh_asset():errors.append(name+': missing face')
  if not body or not body.get_skeletal_mesh_asset():errors.append(name+': missing body')
  for c in meshes:
   for i in range(c.get_num_materials()):
    m=c.get_material(i)
    if not m or 'DefaultMaterial' in m.get_path_name():errors.append(name+': missing material on '+c.get_name())
  hair=False
  for c in a.get_components_by_class(unreal.GroomComponent):
   g=c.get_editor_property('groom_asset');b=c.get_editor_property('binding_asset')
   if c.get_name()=='Hair':
    hair=bool(g)
    if not g or not b:errors.append(name+': missing scalp hair or binding')
   if not g:continue
   if b:
    b.get_editor_property('group_infos')
    if b.get_editor_property('groom')!=g:errors.append(name+': groom/binding mismatch '+c.get_name())
    if face and b.get_editor_property('target_skeletal_mesh')!=face.get_skeletal_mesh_asset():errors.append(name+': binding targets wrong face '+c.get_name())
   row['grooms'].append({'component':c.get_name(),'asset':g.get_path_name(),'binding':b.get_path_name() if b else None,'cards':len(g.get_editor_property('hair_groups_cards'))})
  if not hair:errors.append(name+': no scalp hair')
 finally:A.destroy_actor(a)
 report.append(row)
Path(unreal.Paths.project_saved_dir(),'MetaHumanRenderingValidation.json').write_text(json.dumps({'characters':report,'errors':errors},indent=2))
if errors:raise RuntimeError('\n'.join(errors))
print('METAHUMAN_RENDERING_VALIDATION_PASSED',len(report))
