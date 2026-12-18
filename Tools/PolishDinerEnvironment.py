"""Final diner lighting, readable parking and counter approach; preserve existing town."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);world=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');tag='EvergreenDinerDetail';O=unreal.Vector(108000,-67800,0)
for a in list(AS.get_all_level_actors()):
 if tag in map(str,a.tags):AS.destroy_actor(a)
for a in AS.get_all_level_actors():
 label=a.get_actor_label();p=a.get_actor_location()
 if label=='Evelyns Diner / amber pool':
  a.point_light_component.set_intensity(1200);a.point_light_component.set_attenuation_radius(750);a.point_light_component.set_light_color(unreal.LinearColor(1,.72,.42))
 # Move the previously identified lodge trees fully clear of both bends.
 if label=='Riverside Hotel / CFI_Foliage' and 25900<p.x<26300 and 30800<p.y<31400:a.set_actor_location(unreal.Vector(27200,p.y-2400,p.z),False,False)
 # Keep the table-like recovered hotel prop out of the road shoulder.
 if a.get_name()=='StaticMeshActor_4887':a.set_actor_location(p+unreal.Vector(0,-1500,0),False,False)
def tagged(a,n):a.set_actor_label(n);a.tags=[unreal.Name(tag)];a.set_folder_path('Region/Evelyns Diner');return a
cube=unreal.load_asset('/Engine/BasicShapes/Cube');walnut=unreal.load_asset('/Game/Evergreen/Reception/Materials/MI_Walnut');paint=unreal.load_asset('/Game/Evergreen/World/Materials/M_RoadMarking')
def box(n,p,size,material,collision=False):
 a=tagged(AS.spawn_actor_from_class(unreal.StaticMeshActor,O+unreal.Vector(*p)),n);a.set_actor_scale3d(unreal.Vector(*(v/100 for v in size)));c=a.static_mesh_component;c.set_static_mesh(cube);c.set_material(0,material);c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if collision else unreal.CollisionEnabled.NO_COLLISION);c.set_editor_property('can_ever_affect_navigation',collision);return a
box('Evelyns Diner / warm wood ceiling',(0,-600,329),(1590,1190,4),walnut)
for x in [-1500,-1150,-800,800,1150,1500]:box('Evelyns Diner / parking stall line',(x,1400,1),(9,620,.6),paint)
for side in [-1,1]:box('Evelyns Diner / parking end line',(side*1150,1090,1),(700,9,.6),paint)
for x in [-430,430]:
 a=tagged(AS.spawn_actor_from_class(unreal.RectLight,O+unreal.Vector(x,-55,180),unreal.Rotator(yaw=-90)),'Evelyns Diner / soft window fill');c=a.rect_light_component;c.set_intensity(1800);c.set_attenuation_radius(1900);c.set_light_color(unreal.LinearColor(1,.91,.78));c.set_source_width(300);c.set_source_height(180);c.set_cast_shadows(False)
if not unreal.EvergreenMigrationEditorLibrary.build_regional_navigation():raise RuntimeError('Diner navigation rebuild failed')
if not unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Evergreen/Maps/DesertLantern_Motel'):raise RuntimeError('Map save failed')
print('DINER_ENVIRONMENT_POLISH_COMPLETE')
