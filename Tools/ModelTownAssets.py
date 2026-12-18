"""Original small-town architecture; reused motel furniture is assembled in Unreal.
Produces completed static meshes with open doorways, material slots and trim.
Run Blender background: --python Tools/ModelTownAssets.py -- Saved/WorldSource
"""
from pathlib import Path
import bpy,sys,math
script=Path(__file__).with_name('ModelReception.py').read_text();script=script[:script.index('\ndef desk():')].replace('    obj.name = name\n    bpy.context.scene.cursor.location = (0, 0, 0)',"""    obj.name = name
    # FBX's Unreal import changes handedness. Reflect Y here so authored regional
    # coordinates survive import exactly, including the open doorways.
    import bmesh
    bpy.context.scene.cursor.location=(0,0,0)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    for vertex in obj.data.vertices: vertex.co.y=-vertex.co.y
    bm=bmesh.new();bm.from_mesh(obj.data);bmesh.ops.reverse_faces(bm,faces=list(bm.faces));bm.to_mesh(obj.data);bm.free()
    layer=obj.data.uv_layers.active or obj.data.uv_layers.new(name='SurfaceUV')
    for face in obj.data.polygons:
        axis=max(range(3),key=lambda a:abs(face.normal[a]))
        uv_axes=[a for a in range(3) if a!=axis]
        for loop in face.loop_indices:
            co=obj.data.vertices[obj.data.loops[loop].vertex_index].co
            layer.data[loop].uv=(co[uv_axes[0]],co[uv_axes[1]])""")
exec(script)
for name in ['Brick','Roof','RoadMarking','Gravel','StoreGreen','Vinyl']:
 mats[name]=bpy.data.materials.new(name)

def shell(name,wood=False):
 # Front is +Y. No invisible solid wall fills the two metre entrance.
 box('Tiled public floor',(0,-6,-.075),(16,12,.15),'Tile',.005)
 box('Brick rear wall left',(-2,-12,1.7),(12,.30,3.4),'Brick',.008)
 box('Brick rear pier',(7,-12,1.7),(2,.30,3.4),'Brick',.008)
 box('Rear door lintel',(4.8,-12,3.05),(1.6,.30,.7),'Brick',.006)
 for x in [-8,8]:
  box('Side wall',(x,-6,1.7),(.30,12,3.4),'DarkWood' if wood else 'Brick',.008)
  for z in [.3,1,1.7,2.4,3.1]:box('Side clapboard course',(x+(-.16 if x<0 else .16),-6,z),(.04,12,.035),'Walnut',.003)
 for x in [-7.8,-5,-2,2,5,7.8]:box('Storefront masonry pier',(x,0,1.7),(.36,.32,3.4),'DarkWood' if wood else 'Brick',.008)
 for lo,hi in [(-7.6,-5.2),(-4.8,-2.2),(2.2,4.8),(5.2,7.6)]:
  mid=(lo+hi)/2;w=hi-lo
  box('Window brick apron',(mid,0,.36),(w,.30,.72),'Brick',.005)
  box('Shop window glass',(mid,0,1.7),(w,.035,1.8),'Glass',.001)
  for x in [lo,hi,(lo+hi)/2]:box('Timber mullion',(x,.07,1.72),(.065,.11,1.94),'DarkWood',.004)
  for z in [.77,2.65]:box('Timber sill and lintel',(mid,.07,z),(w+.12,.14,.11),'Walnut',.005)
 for x in [-1.1,1.1]:box('Entrance jamb',(x,.04,1.4),(.18,.27,2.8),'DarkWood',.008)
 box('Door transom',(0,0,3.02),(2.4,.18,.72),'Glass',.002)
 box('Storefront top beam',(0,.02,3.12),(16,.42,.3),'Walnut',.01)
 box('Timber sign fascia',(0,.22,3.58),(15.8,.25,.64),'StoreGreen',.012)
 for z in [3.23,3.9]:box('Fascia cornice',(0,.24,z),(16.25,.34,.10),'Bronze',.007)
 box('Flat roof',(0,-6,3.94),(16.6,12.6,.18),'Roof',.012)
 for x in [-8.2,8.2]:box('Parapet coping',(x,-6,4.1),(.22,12.6,.24),'Roof',.008)
 for y in [-12.2,.2]:box('Parapet coping',(0,y,4.1),(16.6,.22,.24),'Roof',.008)
 # Copper downpipes; their small profiles don't obstruct the entrance.
 for x in [-7.9,7.9]:cylinder('Copper rainwater pipe',(x,.25,1.55),.045,3.1,'Bronze',vertices=12)
 export(name)

shell('DinerShell');shell('TimberStoreShell',True)
# Upholstered diner booth with a table and two inward-facing seats.
for x in [-.95,.95]:
 box('Vinyl bench cushion',(x,0,.49),(.68,1.65,.16),'Vinyl',.065)
 box('Vinyl back',(x+(-.30 if x<0 else .30),0,.94),(.16,1.67,.94),'Vinyl',.06)
 box('Timber bench base',(x,0,.24),(.64,1.58,.44),'DarkWood',.025)
 for y in [-.76,.76]:box('Chrome edge seam',(x+(-.40 if x<0 else .40),y,.86),(.035,.035,1.1),'Bronze',.005)
cylinder('Table pedestal',(0,0,.39),.085,.78,'Bronze');cylinder('Table foot',(0,0,.06),.32,.08,'Bronze')
box('Laminate table',(0,0,.81),(.95,1.65,.065),'White',.04)
box('Napkin dispenser',(0,.52,.92),(.17,.17,.18),'Bronze',.025)
export('DinerBooth')
# Open counter has a work aisle behind it.
box('Counter base',(0,0,.50),(5,.75,1),'DarkWood',.018)
for x in [-2.3+i*.25 for i in range(19)]:box('Counter bead',(x,.39,.50),(.23,.03,.87),'StoreGreen',.007)
box('Counter top',(0,0,1.04),(5.15,1.0,.10),'White',.025)
for x in [-1.8,-.6,.6,1.8]:
 cylinder('Stool pedestal',(x,.94,.35),.045,.65,'Bronze');cylinder('Stool foot',(x,.94,.035),.21,.045,'Bronze');cylinder('Round vinyl seat',(x,.94,.71),.26,.12,'Vinyl',vertices=32)
export('DinerCounter')
# Complete street light with bent arm and enamel housing.
cylinder('Fluted street pole',(0,0,2.5),.065,5,'Black',top=.045)
cylinder('Pole base',(0,0,.16),.18,.32,'Black')
box('Lamp arm',(.40,0,4.95),(.85,.09,.09),'Black',.035)
box('Lamp canopy',(.80,0,4.84),(.50,.32,.14),'Black',.055)
box('Lamp glass',(.80,0,4.76),(.40,.25,.035),'Shade',.014)
export('TownStreetlight')
# Weathered modest timber home with a real gable roof.
box('House floor',(0,-4,.1),(10,8,.2),'Plaster',.01)
for x in [-5,5]:box('Clapboard side',(x,-4,1.6),(.20,8,3.2),'Beige',.006)
box('Rear siding',(0,-8,1.6),(10,.2,3.2),'Beige',.006)
for lo,hi in [(-5,-.6),(.6,5)]:box('Front siding',((lo+hi)/2,0,1.6),(hi-lo,.2,3.2),'Beige',.006)
box('Door lintel',(0,0,2.84),(1.2,.2,.72),'Beige',.006)
for z in [.25+i*.18 for i in range(16)]:
 for x in [-5.12,5.12]:box('Horizontal clapboard reveal',(x,-4,z),(.035,8,.018),'DarkWood',.001)
for side in [-1,1]:
 o=box('Pitched metal roof',(side*2.6,-4,4.0),(5.55,8.6,.14),'Roof',.008);o.rotation_euler.y=math.radians(side*18)
box('Porch canopy',(0,.9,2.7),(4,2,.12),'Roof',.008)
for x in [-1.8,1.8]:box('Porch post',(x,1.65,1.35),(.13,.13,2.7),'DarkWood',.006)
export('PineHollowHouse')
# Industrial mill hall with folded corrugated cladding and sawtooth roofs.
box('Mill slab',(0,-12,-.12),(28,24,.24),'Plaster',.005)
for x in [-14,14]:
 box('Industrial wall',(x,-12,3.5),(.2,24,7),'Roof',.002)
 for y in [-23.8+i*.36 for i in range(67)]:box('Corrugated seam',(x+(-.12 if x<0 else .12),y,3.5),(.06,.045,7),'Beige',.001)
box('Rear industrial wall',(0,-24,3.5),(28,.2,7),'Roof',.002)
for lo,hi in [(-14,-3),(3,14)]:box('Mill front panel',((lo+hi)/2,0,3.5),(hi-lo,.2,7),'Roof',.002)
box('Loading door lintel',(0,0,6.2),(6,.2,1.6),'Roof',.002)
for x in [-7,7]:
 o=box('Sawtooth pitched roof',(x,-12,7.5),(14.6,24.6,.15),'Roof',.002);o.rotation_euler.y=math.radians(-8)
export('LumberMillHall')
# Imported business sign, not a runtime primitive.
box('Painted timber sign',(0,0,0),(4.5,.16,.8),'StoreGreen',.025)
for x in [-2.1,2.1]:box('Sign post',(x,0,-1.4),(.14,.18,3),'DarkWood',.008)
export('TownRoadSign')
# Convert the exact authored road topology without axis reinterpretation.
for path in sorted(OUTPUT.glob('Regional*.obj')):
 vertices=[];faces=[]
 for line in path.read_text().splitlines():
  if line.startswith('v '):vertices.append(tuple(map(float,line.split()[1:])))
  elif line.startswith('f '):faces.append(tuple(int(i)-1 for i in line.split()[1:]))
 mesh=bpy.data.meshes.new(path.stem);mesh.from_pydata(vertices,[],faces);mesh.update();o=bpy.data.objects.new(path.stem,mesh);bpy.context.collection.objects.link(o);material(o,'Asphalt' if 'Asphalt' in path.stem else 'RoadMarking' if 'Marking' in path.stem else 'Gravel' if 'Gravel' in path.stem else 'Green')
 export(path.stem)
print('TOWN_MESHES_EXPORTED')
