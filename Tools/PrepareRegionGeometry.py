"""Original continuous road/terrain meshes. Uses the user's region.png topology.
Offline dependency: Shapely in Saved/WorldPython. No runtime procedural roads.
"""
from pathlib import Path
import json,math,sys,random
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'Saved/WorldPython'))
from shapely.geometry import LineString,Point,box
from shapely.ops import unary_union,triangulate
from shapely import constrained_delaunay_triangles
out=root/'Saved/WorldSource';out.mkdir(exist_ok=True)
# Unreal centimetres. Shared coordinates are actual road junctions.
motel=[(1450,-334),(4700,-334),(6200,-334),(9500,-420),(13000,100),(16500,850),(20000,1850),(23500,2650),(27500,2850),(30000,2600)]
forest=[(30000,2600),(41000,3000),(52000,-2000),(62500,-11000),(74000,-20500),(86000,-23000),(96000,-33000),(104000,-45000),(115000,-50000)]
def smooth(points):
 result=[]
 for i in range(len(points)-1):
  p0=points[max(0,i-1)];p1=points[i];p2=points[i+1];p3=points[min(len(points)-1,i+2)]
  for k in range(max(2,int(math.dist(p1,p2)/400))):
   t=k/max(2,int(math.dist(p1,p2)/400));result.append(tuple(.5*((2*p1[a])+(-p0[a]+p2[a])*t+(2*p0[a]-5*p1[a]+4*p2[a]-p3[a])*t*t+(-p0[a]+3*p1[a]-3*p2[a]+p3[a])*t**3) for a in range(2)))
 result.append(points[-1]);return result
roads=[dict(id='motel_approach',points=motel,width=720,existing=True),dict(id='forest_highway',points=smooth(forest),width=780),
 dict(id='main_street',points=[(115000,-50000),(115000,-65000),(115000,-80000),(122000,-95000),(140000,-103000),(160000,-105000)],width=840),
 dict(id='north_cross_street',points=[(97000,-65000),(103000,-65000),(115000,-65000),(129000,-65000)],width=700),
 dict(id='south_cross_street',points=[(97000,-80000),(103000,-80000),(115000,-80000),(129000,-80000)],width=700),
 dict(id='residential_loop',points=[(103000,-65000),(97000,-59000),(91000,-62000),(89000,-71000),(88400,-76500),(90000,-80000),(97000,-80000)],width=640),
 dict(id='west_town_street',points=[(103000,-65000),(103000,-80000)],width=680),
 dict(id='east_town_street',points=[(129000,-65000),(129000,-80000)],width=680),
 dict(id='commercial_service',points=[(103000,-80000),(103000,-92000),(112000,-99000),(122000,-95000)],width=640),
 dict(id='mill_road',points=smooth([(115000,-50000),(125000,-42000),(137000,-39000),(149000,-44000),(153000,-51000)]),width=640),
 dict(id='lodge_road',points=smooth([(30000,2600),(34000,14000),(31000,25000),(28000,31500),(26200,31320),(24150,30480),(23500,30830)]),width=640),
 dict(id='garage_service_road',points=[(129000,-65000),(129000,-59000),(128000,-56900)],width=640),
 dict(id='fuel_access',points=[(52000,-2000),(52000,3500),(57500,3500),(62500,-11000)],width=600)]
# Junction must be identical to the forest interpolation's control point.
# Catmull-Rom includes each control point exactly.
places=[
 ('motel','Desert Lantern Motel',(1450,-334,0),(1450,-334,0),0,0),
 ('diner',"Evelyn's Diner",(108000,-67800,0),(108000,-66600,0),360,1380),
 ('supply','General Supply Store',(119000,-67800,0),(119000,-66600,0),420,1200),
 ('garage',"Bennett's Auto Repair",(129000,-55800,0),(128000,-56900,0),480,1080),
 ('fuel','Gas & Convenience',(55000,5200,0),(55000,3500,0),0,0),
 ('sheriff',"Sheriff's Office",(124000,-82800,0),(124000,-81600,0),0,0),
 ('real_estate','Real Estate Office',(111000,-82800,0),(111000,-81600,0),540,1020),
 ('mill','Abandoned Lumber Mill',(154000,-53000,0),(153000,-51000,0),0,0),
 ('hotel','Riverside Hotel · Future expansion',(23500,32600,0),(23500,30830,0),0,0),
 ('residential','Pine Hollow homes',(91000,-66000,0),(90000,-67000,0),0,0),
 ('commercial','Future commercial district',(108000,-94500,0),(108000,-93000,0),0,0)]
# Explicit access roads connect parking to the same graph used by the waypoint.
roads.extend([
 dict(id='diner_access',points=[(108000,-65000),(108000,-66600)],width=600),
 dict(id='supply_access',points=[(119000,-65000),(119000,-66600)],width=600),
 dict(id='civic_access',points=[(124000,-80000),(124000,-81600)],width=600),
 dict(id='estate_access',points=[(111000,-80000),(111000,-81600)],width=600)])
# Access intersections must also be vertices on their parent streets.
roads[3]['points']=[(97000,-65000),(103000,-65000),(108000,-65000),(115000,-65000),(119000,-65000),(129000,-65000)]
roads[4]['points']=[(97000,-80000),(103000,-80000),(111000,-80000),(115000,-80000),(124000,-80000),(129000,-80000)]
roads[1]['points']=smooth(forest) # no alternate world-space scale
def road_height(x):return 10*max(0,min(1,(33000-x)/3000))
for r in roads:r['points']=[list(p)+[road_height(p[0])] for p in r['points']]
data={'reference':'region.png — conceptual topology, not scale','roads':roads,'destinations':[dict(id=i,name=n,location=p,parking=a,opens=o,closes=c) for i,n,p,a,o,c in places]}
(root/'Tools/RegionLayout.json').write_text(json.dumps(data,indent=2))

def obj(name,verts,faces):
 with (out/(name+'.obj')).open('w') as f:
  f.write('o '+name+'\n')
  for x,y,z in verts:f.write(f'v {x/100:.6f} {y/100:.6f} {z/100:.6f}\n')
  for face in faces:
   a,b,c=[verts[i] for i in face]
   if (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])<0:face=tuple(reversed(face))
   f.write('f '+' '.join(str(v+1) for v in face)+'\n')

def flat(name,shape,z):
 verts=[];faces=[]
 for t in constrained_delaunay_triangles(shape).geoms:
  c=list(t.exterior.coords)[:3];i=len(verts);verts.extend((x,y,z+road_height(x)) for x,y in c);faces.append((i,i+1,i+2))
 obj(name,verts,faces)
road_shapes=[LineString([p[:2] for p in r['points']]).buffer(r['width']/2,cap_style=1,join_style=1) for r in roads]
# Aprons connect actual parking to street edges, rather than leaving dirt gaps.
for d in data['destinations']:
 if d['id'] in ['diner','supply','sheriff','real_estate']:
  x,y,_=d['location'];road_shapes.append(box(x-1800,y+5,x+1800,y+2450))
 if d['id']=='fuel':road_shapes.append(box(53000,3000,57000,5195))
 if d['id']=='garage':road_shapes.append(box(125500,-59000,131500,-55805))
road_shapes.append(box(22000,29850,25200,31800)) # Riverside arrival and turning apron
road_shapes.append(box(2600,-1800,4900,1100)) # parking turnaround for the existing sedan
road=unary_union(road_shapes);flat('RegionalAsphalt',road,0)
shoulder=road.buffer(500).difference(road)
# Fill the entire terrain cutout, grading the shoulder smoothly to the forest floor.
verts=[];faces=[]
for t in constrained_delaunay_triangles(shoulder).geoms:
 i=len(verts)
 for x,y in list(t.exterior.coords)[:3]:
  blend=max(0,min(1,road.distance(Point(x,y))/500));inner=road_height(x)-2
  verts.append((x,y,inner+(-10-inner)*blend))
 faces.append((i,i+1,i+2))
obj('RegionalGravel',verts,faces)
# Double yellow centerlines and intermittent white edge marking; authored mesh.
markings=[]
for r in roads:
 if r.get('existing'):continue
 line=LineString([p[:2] for p in r['points']]);length=line.length
 for k in range(0,int(length),1400):
  if k+650>length:continue
  p=line.interpolate(k);q=line.interpolate(k+650);dx=q.x-p.x;dy=q.y-p.y;norm=max(1,math.hypot(dx,dy));off=12
  for side in [-1,1]:markings.append(LineString([(p.x-dy/norm*off*side,p.y+dx/norm*off*side),(q.x-dy/norm*off*side,q.y+dx/norm*off*side)]).buffer(4.5,cap_style=2))
flat('RegionalRoadMarking',unary_union(markings),.35)
# A rolling terrain skirt is flattened around roads and populated businesses.
roadlines=[LineString([p[:2] for p in r['points']]) for r in roads]
def height(x,y):
 if any(math.hypot(x-d['location'][0],y-d['location'][1])<(5500 if d['id']=='hotel' else 2600) for d in data['destinations']):return -10
 distance=road.distance(Point(x,y))
 if 87000<x<134000 and -101000<y<-54000:return -10
 blend=max(0,min(1,(distance-500)/5500));return -10+blend*blend*(700+480*math.sin(x/11000)*math.cos(y/18000))
verts=[];faces=[];xs=range(12000,170001,2000);ys=range(-120000,64001,2000)
# Cut the terrain exactly at the road shoulder: terrain can never cover asphalt.
cut=road.buffer(500)
for x in xs:
 for y in ys:
  cell=box(x,y,x+2000,y+2000).difference(cut)
  if cell.is_empty:continue
  for t in constrained_delaunay_triangles(cell).geoms:
   coords=list(t.exterior.coords)[:3];i=len(verts);verts.extend((a,b,height(a,b)) for a,b in coords);faces.append((i,i+1,i+2))
obj('RegionalTerrain',verts,faces)
# One smooth, collision-bearing shoulder/terrain mesh will be generated in Blender;
# flattening sampled edges above avoids a curb at the road handoff.
print('REGION_GEOMETRY',len(roads),len(places),'forest distance',LineString([p[:2] for p in roads[1]['points']]).length/100,'m')
