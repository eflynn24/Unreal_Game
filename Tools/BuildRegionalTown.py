"""Assemble the open-world extension. Only tagged town actors are replaced.
Existing motel, reception, cinematics, vehicles and original content stay intact.
"""
import unreal,math,json,random,runpy
from pathlib import Path
root=Path(unreal.Paths.project_dir());source=root/'Saved/WorldSource';data=json.loads((root/'Tools/RegionLayout.json').read_text());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);AT=unreal.AssetToolsHelpers.get_asset_tools();E=unreal.EditorAssetLibrary;ML=unreal.MaterialEditingLibrary
BASE='/Game/Evergreen/World';MAP='/Game/Evergreen/Maps/DesertLantern_Motel';TAG='EvergreenRegionGenerated'
world=unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world:raise RuntimeError('Motel map missing')
for a in list(AS.get_all_level_actors()):
 if TAG in [str(t) for t in a.tags]:AS.destroy_actor(a)

def original_material(name,color,rough=.8):
 path=BASE+'/Materials/M_'+name
 m=unreal.load_asset(path)
 if not m:
  m=AT.create_asset('M_'+name,BASE+'/Materials',unreal.Material,unreal.MaterialFactoryNew())
  node=ML.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-250,0);node.constant=unreal.LinearColor(*color,1);ML.connect_material_property(node,'',unreal.MaterialProperty.MP_BASE_COLOR)
  r=ML.create_material_expression(m,unreal.MaterialExpressionConstant,-250,180);r.r=rough;ML.connect_material_property(r,'',unreal.MaterialProperty.MP_ROUGHNESS);ML.recompile_material(m);E.save_loaded_asset(m)
 return m
extra={
 'Brick':original_material('AgedBrick',(.25,.12,.075)),
 'Roof':original_material('PatinatedRoof',(.11,.14,.13)),
 'RoadMarking':original_material('RoadMarking',(.57,.42,.14)),
 'Gravel':original_material('Gravel',(.20,.21,.17)),
 'StoreGreen':original_material('StoreGreen',(.035,.12,.10),.6),
 'Vinyl':original_material('DinerVinyl',(.22,.07,.045),.48)}
meshes={}
for f in sorted(source.glob('*.fbx')):
 name='SM_'+f.stem;path=BASE+'/Meshes/'+name;mesh=unreal.load_asset(path)
 if not mesh or f.stat().st_mtime>(root/("Content/Evergreen/World/Meshes/"+name+".uasset")).stat().st_mtime:
  task=unreal.AssetImportTask();task.filename=str(f);task.destination_path=BASE+'/Meshes';task.destination_name=name;task.automated=True;task.save=True;task.replace_existing=True
  options=unreal.FbxImportUI();options.import_mesh=True;options.import_as_skeletal=False;options.import_materials=False;options.import_textures=False;options.static_mesh_import_data.combine_meshes=True;options.static_mesh_import_data.generate_lightmap_u_vs=True;task.options=options;AT.import_asset_tasks([task]);mesh=unreal.load_asset(path)
 if not mesh:raise RuntimeError('Missing mesh '+name)
 slots=list(mesh.static_materials)
 for i,slot in enumerate(slots):
  label=str(slot.material_slot_name)
  material=extra.get(label) or unreal.load_asset('/Game/Evergreen/Reception/Materials/MI_'+label)
  if material:slot.material_interface=material;slots[i]=slot
 mesh.set_editor_property("static_materials",slots)
 body=mesh.get_editor_property('body_setup')
 if body:
  body.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
  body.set_editor_property('double_sided_geometry',True)
 E.save_loaded_asset(mesh);meshes[f.stem]=mesh

def tagged(a,label):a.set_actor_label(label);a.tags=[unreal.Name(TAG)];a.set_folder_path('Region/Town');return a

def prop(name,mesh,p,yaw=0,scale=(1,1,1),collision=True):
 a=tagged(AS.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(*p),unreal.Rotator(yaw=yaw)),name)
 c=a.static_mesh_component;c.set_static_mesh(meshes.get(mesh) or unreal.load_asset(mesh));a.set_actor_scale3d(unreal.Vector(*scale));c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if collision else unreal.CollisionEnabled.NO_COLLISION);c.set_editor_property('can_ever_affect_navigation',collision);c.set_editor_property('mobility',unreal.ComponentMobility.STATIC);return a

def text(label,content,p,yaw=90,size=45,color=(.91,.84,.64)):
 a=tagged(AS.spawn_actor_from_class(unreal.TextRenderActor,unreal.Vector(*p),unreal.Rotator(yaw=yaw)),label);c=a.text_render;c.set_text(content);c.set_world_size(size);c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER);c.set_text_render_color(unreal.Color(*[int(v*255) for v in color],255));return a

def light(label,p,intensity=350):
 a=tagged(AS.spawn_actor_from_class(unreal.PointLight,unreal.Vector(*p)),label);c=a.point_light_component;c.set_intensity(intensity);c.set_attenuation_radius(1100);c.set_light_color(unreal.LinearColor(1,.8,.56));c.set_cast_shadows(False);return a
for n in ['RegionalTerrain','RegionalAsphalt','RegionalGravel','RegionalRoadMarking']:prop(n,n,(0,0,0),collision='Marking' not in n)
# Diner and supply store are open, furnished and physically enterable.
for id,mesh in [('diner','DinerShell'),('supply','TimberStoreShell')]:
 d=next(p for p in data['destinations'] if p['id']==id);x,y,z=d['location'];prop(d['name'],mesh,(x,y,z));text(d['name']+' fascia',d['name'].upper(),(x,y+42,z+354),size=52)
 for side in [-1,1]:prop('Front door planter','/Game/Evergreen/Reception/Meshes/SM_PottedPlant',(x+side*175,y+75,0),scale=(1.1,1.1,1.1),collision=False)
 if id=='diner':
  for side in [-1,1]:
   for row in [0,1]:prop('Diner upholstered booth','DinerBooth',(x+side*580,y-350-row*470,0),90)
  prop('Diner service counter','DinerCounter',(x+410,y-980,0))
  prop('Fresh coffee brewer','/Game/Evergreen/Reception/Meshes/SM_CoffeeBrewer',(x+420,y-970,110),180,collision=False)
  prop('Diner wall clock','/Game/Evergreen/Reception/Meshes/SM_AnalogClock',(x,y-1180,230),-90,collision=False)
  for dx in [-430,430]:light('Warm diner pendant',(x+dx,y-560,290),450)
 else:
  prop('Store service counter','DinerCounter',(x,y-650,0))
  for dx in [-590,590]:
   for dy in [-330,-830]:prop('Supplies shelving','/Game/Evergreen/Motel/Meshes/SM_LinenShelves',(x+dx,y+dy,0),90,collision=True)
  light('Supply shop light',(x,y-400,290),600)
 text('Business hours',('OPEN 6 AM - 11 PM' if id=='diner' else 'OPEN 7 AM - 8 PM'),(x-400,y+24,220),size=18)
# Foundational businesses are recognizable exteriors; their deeper systems are deferred.
for id in ['garage','sheriff','real_estate','fuel']:
 d=next(p for p in data['destinations'] if p['id']==id);x,y,z=d['location'];turn=180 if id in ['garage','fuel'] else 0;front=-1 if turn else 1
 prop(d['name'],'TimberStoreShell',(x,y,z),turn);text(d['name']+' sign',d['name'].upper(),(x,y+front*42,z+354),yaw=90+turn,size=39)
 if id in ['garage','fuel']:text('Service information','LOCAL SERVICE  /  INDEPENDENTLY OWNED',(x,y+front*24,235),yaw=90+turn,size=17)
# Vacant storefronts, restrained mix of paint and timber, separate residential loop.
for i,(x,y) in enumerate([(101000,-67800),(126000,-67800),(100000,-82800),(119000,-82800)]):
 prop('Old Main Street storefront '+str(i),'TimberStoreShell',(x,y,0));text('Local shop sign '+str(i),['HOLLOW BOOKS','FOR LEASE','PINE COUNTY POST','MERCER HARDWARE'][i],(x,y+42,354),size=38)
for i,(x,y) in enumerate([(92000,-63800),(87500,-68000),(91500,-76500),(96000,-62000),(96500,-83000)]):
 prop('Pine Hollow home '+str(i),'PineHollowHouse',(x,y,0),[0,90,180,20,0][i]);prop('Residential bench','/Game/Evergreen/Motel/Meshes/SM_PorchChair',(x+175,y+100,0),collision=False)
prop('Former lumber mill','LumberMillHall',(154000,-54000,0),0)
text('Mill faded ownership sign','PINE HOLLOW TIMBER CO.  /  CLOSED',(154000,-53960,590),size=75,color=(.45,.42,.31))
for i in range(4):prop('Mill discarded crate','/Game/Evergreen/Motel/Meshes/SM_Crate',(152800+i*150,-52800,0),i*32)
# Street furniture and parking signs make intersections and entries legible.
for i,x in enumerate(range(99000,128001,3000)):
 for y in [-65600,-80600]:
  prop('Town streetlight','TownStreetlight',(x,y,0),90);light('Streetlight pool',(x,y+80,478),220)
for p,label in [((34500,3900,230),'MAIN STREET  1.2 km'),((111000,-48800,230),'DOWNTOWN  /  KEEP RIGHT'),((118000,-51000,230),'OLD MILL ROAD'),((23500,32000,230),'RIVERSIDE HOTEL')]:
 prop('Road direction board','TownRoadSign',p);text('Road direction lettering',label,(p[0],p[1]+13,p[2]),size=22)
# Runtime owner and shared routing data.
region=tagged(AS.spawn_actor_from_class(unreal.load_class(None,'/Script/EvergreenVentures.EvergreenRegionManager'),unreal.Vector()),'Evergreen county roads and story')
rs=[]
for row in data['roads']:
 r=unreal.RegionalRoad();r.set_editor_properties({'id':unreal.Name(row['id']),'points':[unreal.Vector(*p) for p in row['points']],'width':float(row['width'])});rs.append(r)
ds=[]
for row in data['destinations']:
 d=unreal.RegionalDestination();d.set_editor_properties({'id':unreal.Name(row['id']),'name':row['name'],'location':unreal.Vector(*row['location']),'parking':unreal.Vector(*row['parking']),'opens':row['opens'],'closes':row['closes']});ds.append(d)
region.set_editor_properties({'roads':rs,'destinations':ds,'telephone':unreal.Vector(80,-81,110)})
forest=region.get_component_by_class(unreal.HierarchicalInstancedStaticMeshComponent);forest.set_static_mesh(unreal.load_asset('/Game/Evergreen/Reception/Meshes/SM_WindowFir'));forest.clear_instances();rng=random.Random(2771);transforms=[]
for road in data['roads']:
 if road.get('existing') or road['id'] in ['north_cross_street','south_cross_street','west_town_street','east_town_street']:continue
 pts=road['points']
 for j in range(1,len(pts)):
  a,b=pts[j-1],pts[j];length=math.dist(a,b);n=max(1,int(length/1800))
  for k in range(n):
   t=k/n;cx=a[0]+(b[0]-a[0])*t;cy=a[1]+(b[1]-a[1])*t;nx=-(b[1]-a[1])/max(length,1);ny=(b[0]-a[0])/max(length,1)
   for side in [-1,1]:
    for row in [0,1,2]:
     across=side*(1500+row*1800+rng.uniform(-250,450));x=cx+nx*across;y=cy+ny*across
     if 86500<x<134000 and -102000<y<-53500:continue
     if any(math.hypot(x-d["location"][0],y-d["location"][1])<(5500 if d["id"]=="hotel" else 2600) for d in data["destinations"]):continue
     # Far hills are visible beyond the denser near-road band.
     s=rng.uniform(1.15,2.3);tr=unreal.Transform(location=unreal.Vector(x,y,-30),rotation=unreal.Rotator(yaw=rng.uniform(0,360)),scale=unreal.Vector(s,s,s));transforms.append(tr)
forest.add_instances(transforms,False,False)
if not unreal.EvergreenMigrationEditorLibrary.build_regional_navigation():raise RuntimeError('Regional navigation failed')
if not unreal.EditorLoadingAndSavingUtils.save_map(world,MAP):raise RuntimeError('Regional map save failed')
report={'roads':len(rs),'destinations':len(ds),'trees':len(transforms),'newMeshes':list(meshes),'reference':'region.png','motelActorsPreserved':True}
(root/'Saved/RegionalTownBuild.json').write_text(json.dumps(report,indent=2));print('REGION_BUILD_COMPLETE',report)
