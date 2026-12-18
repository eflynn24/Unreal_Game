"""Keep direction-board posts outside both driving lanes; preserve their lettering."""
import unreal,math,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);world=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');data=json.loads((root/'Tools/RegionLayout.json').read_text());actors=list(AS.get_all_level_actors());report=[]
def closest(p):
 best=None
 for r in data['roads']:
  for a,b in zip(r['points'],r['points'][1:]):
   dx,dy=b[0]-a[0],b[1]-a[1];n=dx*dx+dy*dy
   t=max(0,min(1,((p.x-a[0])*dx+(p.y-a[1])*dy)/n)) if n else 0
   x,y=a[0]+t*dx,a[1]+t*dy;d=math.hypot(p.x-x,p.y-y)
   if best is None or d<best[0]:best=(d,x,y,dx,dy,r['width'])
 return best
for a in actors:
 if a.get_actor_label()!='Road direction board':continue
 p=a.get_actor_location();d,x,y,dx,dy,width=closest(p)
 if d>width/2+700:continue
 if d<1:n=math.hypot(dx,dy);nx,ny=-dy/n,dx/n
 else:nx,ny=(p.x-x)/d,(p.y-y)/d
 q=unreal.Vector(x+nx*(width/2+700),y+ny*(width/2+700),p.z);delta=q-p
 a.set_actor_location(q,False,False)
 for t in actors:
  if t.get_actor_label()=='Road direction lettering' and unreal.Vector.distance(t.get_actor_location(),p)<100:t.set_actor_location(t.get_actor_location()+delta,False,False)
 report.append({'old':[p.x,p.y,p.z],'new':[q.x,q.y,q.z]})
if not unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Evergreen/Maps/DesertLantern_Motel'):raise RuntimeError('Map save failed')
(root/'Saved/RoadSignClearance.json').write_text(json.dumps(report,indent=2));print('ROAD_SIGNS_CLEARED',len(report))
