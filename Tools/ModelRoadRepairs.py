"""Rebuild the existing regional mesh assets, welding shared road vertices.
The pavement itself receives thickness; no covering patches are created.
"""
from pathlib import Path
import bpy,bmesh
s=Path(__file__).with_name('ModelTownAssets.py').read_text();exec(s[:s.index("for name in ['Brick'")])
for n in ['Gravel','RoadMarking']:mats[n]=bpy.data.materials.new(n)
for path in sorted(OUTPUT.glob('Regional*.obj')):
 vertices=[];faces=[]
 for line in path.read_text().splitlines():
  if line.startswith('v '):vertices.append(tuple(map(float,line.split()[1:])))
  elif line.startswith('f '):faces.append(tuple(int(i)-1 for i in line.split()[1:]))
 mesh=bpy.data.meshes.new(path.stem);mesh.from_pydata(vertices,[],faces);mesh.update()
 bm=bmesh.new();bm.from_mesh(mesh);bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.00001);bm.normal_update()
 for face in bm.faces:
  if face.normal.z<0:face.normal_flip()
 bm.normal_update();bm.to_mesh(mesh);bm.free()
 o=bpy.data.objects.new(path.stem,mesh);bpy.context.collection.objects.link(o);bpy.context.view_layer.objects.active=o;o.select_set(True)
 if path.stem=='RegionalAsphalt':
  m=o.modifiers.new('Solid pavement construction','SOLIDIFY');m.thickness=.45;m.offset=-1;bpy.ops.object.modifier_apply(modifier=m.name)
 material(o,'Asphalt' if 'Asphalt' in path.stem else 'RoadMarking' if 'Marking' in path.stem else 'Gravel' if 'Gravel' in path.stem else 'Green');export(path.stem)
print('EXISTING_ROAD_MESHES_REBUILT')
