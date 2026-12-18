"""Install original reference-based Evelyn diner, preserving town and motel actors."""
import unreal,json,math
from pathlib import Path
root=Path(unreal.Paths.project_dir());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);AT=unreal.AssetToolsHelpers.get_asset_tools();ML=unreal.MaterialEditingLibrary;E=unreal.EditorAssetLibrary
if not unreal.EvergreenMigrationEditorLibrary.create_diner_seated_animation():raise RuntimeError('Diner seating animation creation failed')
world=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');BASE='/Game/Evergreen/Diner';tag='EvergreenEvelynDiner';origin=unreal.Vector(108000,-67800,0)
def mat(name,col,rough=.6,metal=0,emissive=0):
 path=BASE+'/Materials/M_'+name;m=unreal.load_asset(path)
 if not m:
  m=AT.create_asset('M_'+name,BASE+'/Materials',unreal.Material,unreal.MaterialFactoryNew())
  n=ML.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-200,0);n.constant=unreal.LinearColor(*col,1);ML.connect_material_property(n,'',unreal.MaterialProperty.MP_BASE_COLOR)
  for value,prop,y in [(rough,unreal.MaterialProperty.MP_ROUGHNESS,150),(metal,unreal.MaterialProperty.MP_METALLIC,250)]:
   c=ML.create_material_expression(m,unreal.MaterialExpressionConstant,-200,y);c.r=value;ML.connect_material_property(c,'',prop)
  if emissive:
   c=ML.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-200,350);c.constant=unreal.LinearColor(*(v*emissive for v in col),1);ML.connect_material_property(c,'',unreal.MaterialProperty.MP_EMISSIVE_COLOR)
  ML.recompile_material(m);E.save_loaded_asset(m)
 return m
materials={
 'Clapboard':mat('BlueGreenClapboard',(.035,.24,.22),.73),'RedTrim':mat('PaintedRedTrim',(.42,.025,.018),.4),
 'Chrome':mat('BrushedChrome',(.65,.68,.7),.25,.95),'RedVinyl':mat('BurgundyVinyl',(.25,.012,.02),.28),
 'IvoryTile':mat('IvoryTile',(.65,.55,.39),.45),'RedTile':mat('OxideRedTile',(.28,.045,.025),.48),
 'Amber':mat('AmberGlass',(.75,.27,.035),.25,.2,1.2),'NeonRed':mat('RedNeon',(1,.015,.008),.25,0,5),
 'NeonCyan':mat('CyanNeon',(.015,.7,1),.25,0,4),
 'Brick':unreal.load_asset('/Game/Evergreen/World/Materials/M_AgedBrick'),'Roof':unreal.load_asset('/Game/Evergreen/World/Materials/M_PatinatedRoof'),
 'Gravel':unreal.load_asset('/Game/Evergreen/World/Materials/M_Gravel'),'StoreGreen':unreal.load_asset('/Game/Evergreen/World/Materials/M_StoreGreen')}
meshes={}
for f in sorted((root/'Saved/DinerSource').glob('*.fbx')):
 folder='/Game/Evergreen/Story/Meshes' if f.stem=='ArchiveCabinet' else BASE+'/Meshes'
 task=unreal.AssetImportTask();task.filename=str(f);task.destination_path=folder;task.destination_name='SM_'+f.stem;task.automated=True;task.save=True;task.replace_existing=True
 opts=unreal.FbxImportUI();opts.import_as_skeletal=False;opts.import_materials=False;opts.import_textures=False;opts.static_mesh_import_data.combine_meshes=True;task.options=opts;AT.import_asset_tasks([task]);mesh=unreal.load_asset(folder+'/SM_'+f.stem)
 if not mesh:raise RuntimeError('Import failed '+f.stem)
 slots=list(mesh.static_materials)
 for i,slot in enumerate(slots):
  name=str(slot.material_slot_name);m=materials.get(name) or unreal.load_asset('/Game/Evergreen/Reception/Materials/MI_'+name)
  if not m:raise RuntimeError('Material missing '+name)
  slot.material_interface=m;slots[i]=slot
 mesh.set_editor_property('static_materials',slots);body=mesh.get_editor_property('body_setup');body.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE);body.set_editor_property('double_sided_geometry',True);E.save_loaded_asset(mesh);meshes[f.stem]=mesh
if not {'EvelynDinerShell','EvelynDinerBooth','EvelynDinerAnnex','EvelynEntranceLeaf','ArchiveCabinet'}.issubset(meshes):raise RuntimeError('Diner mesh set is incomplete')
bounds=meshes['EvelynDinerShell'].get_bounding_box()
if bounds.min.y>-1100:raise RuntimeError('FBX handedness mismatch: diner must extend toward negative Y')
# Remove the earlier generic diner and furnishings only.
for a in list(AS.get_all_level_actors()):
 p=a.get_actor_location();label=a.get_actor_label()
 old='EvergreenRegionGenerated' in map(str,a.tags) and abs(p.x-origin.x)<1000 and origin.y-1300<p.y<origin.y+100 and (label in ["Evelyn's Diner","Evelyn's Diner fascia",'Diner upholstered booth','Warm diner pendant','Business hours','Front door planter'])
 if old or tag in map(str,a.tags):AS.destroy_actor(a)
def tagged(a,name):a.set_actor_label(name);a.tags=[unreal.Name(tag)];a.set_folder_path('Region/Evelyns Diner');return a
def prop(name,mesh,p,yaw=0,scale=(1,1,1),collision=True):
 a=tagged(AS.spawn_actor_from_class(unreal.StaticMeshActor,origin+unreal.Vector(*p),unreal.Rotator(yaw=yaw)),name);a.set_actor_scale3d(unreal.Vector(*scale));c=a.static_mesh_component;c.set_static_mesh(meshes[mesh] if mesh in meshes else unreal.load_asset(mesh));c.set_collision_profile_name('BlockAll');c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS if collision else unreal.CollisionEnabled.NO_COLLISION);c.set_editor_property('can_ever_affect_navigation',collision);return a
def text(name,words,p,size=30,color=(240,214,174),material=None):
 a=tagged(AS.spawn_actor_from_class(unreal.TextRenderActor,origin+unreal.Vector(*p),unreal.Rotator(yaw=90)),name);c=a.text_render;c.set_text(words);c.set_world_size(size);c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER);c.set_text_render_color(unreal.Color(*color,255))
 if material:c.set_text_material(material)
 return a
prop('Evelyns Diner / clapboard chrome and checker floor','EvelynDinerShell',(0,0,0))
for x in [-580,580]:
 for y in [-350,-820]:prop('Evelyns Diner / tufted burgundy booth','EvelynDinerBooth',(x,y,0))
prop('Evelyns Diner / vintage jukebox','EvelynJukebox',(-690,-110,0),180,collision=True)
for x in [-430,430]:
 for y in [-350,-820]:
  prop('Evelyns Diner / amber pendant','EvelynPendant',(x,y,330),collision=False)
  a=tagged(AS.spawn_actor_from_class(unreal.PointLight,origin+unreal.Vector(x,y,260)),'Evelyns Diner / amber pool');c=a.point_light_component;c.set_intensity(300);c.set_attenuation_radius(650);c.set_light_color(unreal.LinearColor(1,.62,.24));c.set_cast_shadows(False)
for x in [-190,190]:prop('Evelyns Diner / entrance planter','/Game/Evergreen/Reception/Meshes/SM_PottedPlant',(x,85,0),scale=(1.15,1.15,1.15),collision=False)
for x in [-720,720]:
 for y in [-520,-1000]:prop('Evelyns Diner / booth greenery','/Game/Evergreen/Reception/Meshes/SM_PottedPlant',(x,y,60),scale=(.7,.7,.7),collision=False)
text('Evelyns Diner / rooftop name',"EVELYN'S",(0,14,456),64,(255,65,48))
text('Evelyns Diner / rooftop DINER','DINER',(0,14,397),55,(60,233,250))
text('Evelyns Diner / menu fascia','HAMBURGERS   /   MILKSHAKES   /   HOT DOGS   /   FRENCH FRIES',(0,37,313),21,(39,45,42))
text('Evelyns Diner / open sign','OPEN',(-185,12,179),27,(255,65,48))
text('Evelyns Diner / hours','6 AM - 11 PM',(380,12,88),18)
# Existing framed forest artwork is reused as wall decor.
for x,y,yaw in [(-785,-440,0),(-785,-960,0),(785,-440,180),(785,-960,180)]:
 prop('Evelyns Diner / framed landscape','/Game/Evergreen/Reception/Meshes/SM_ForestArtwork',(x,y,210),yaw,scale=(1.1,1.1,1.1),collision=False)
# Physical radio sits where the spatial diner soundtrack originates.
prop('Evelyns Diner / countertop radio','/Game/Evergreen/Motel/Meshes/SM_ClockRadio',(410,-1050,120),collision=False)
# Back-of-house connects through the service doorway and cross corridor.
prop('Evelyns Diner / kitchen office storage restrooms','EvelynDinerAnnex',(0,0,0))
for x in [-650,-520]:
 prop('Evelyns Diner / stock shelving','/Game/Evergreen/Motel/Meshes/SM_LinenShelves',(x,-1850,0),90)
 prop('Evelyns Diner / store crates','/Game/Evergreen/Motel/Meshes/SM_Crate',(x,-1610,0))
for x in [70,250]:prop('Evelyns Diner / restroom toilet','/Game/Evergreen/Motel/Meshes/SM_GuestToilet',(x,-1990,0))
prop('Evelyns Diner / office chair','/Game/Evergreen/Motel/Meshes/SM_PorchChair',(-200,-1810,0),180)
prop('Evelyns Diner / office paperwork','/Game/Evergreen/Reception/Meshes/SM_Paperwork',(-200,-1700,83),collision=False)
for x in [-600,-200,160,550]:
 a=tagged(AS.spawn_actor_from_class(unreal.PointLight,origin+unreal.Vector(x,-1710,280)),'Evelyns Diner / back room light');c=a.point_light_component;c.set_intensity(240);c.set_attenuation_radius(480);c.set_cast_shadows(False)
DoorClass=unreal.load_class(None,'/Script/EvergreenVentures.EvergreenDinerDoor')
for label,x,y,yaw,width in [('Store',-655,-1360,0,100),('Office',-255,-1360,0,100),('Restrooms',105,-1360,0,100),('Kitchen',495,-1360,0,100)]:
 a=tagged(AS.spawn_actor_from_class(DoorClass,origin+unreal.Vector(x,y,0),unreal.Rotator(yaw=yaw)),'Evelyns Diner / '+label+' door');a.get_editor_property('leaf').set_material(0,unreal.load_asset('/Game/Evergreen/Reception/Materials/MI_Walnut'))
 text('Evelyns Diner / '+label+' plaque',label.upper(),(x+50,y+12,279),18)
for x,yaw in [(-120,0),(120,180)]:
 a=tagged(AS.spawn_actor_from_class(DoorClass,origin+unreal.Vector(x,0,0),unreal.Rotator(yaw=yaw)),'Evelyns Diner / glazed entrance door');c=a.get_editor_property('leaf');c.set_static_mesh(meshes['EvelynEntranceLeaf']);c.set_relative_location(unreal.Vector(),False,False);c.set_relative_scale3d(unreal.Vector(1,1,1))
# An archive cabinet mesh is also imported for the story's physical key interaction.
if not unreal.EvergreenMigrationEditorLibrary.build_regional_navigation():raise RuntimeError('Navigation rebuild failed')
if not unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Evergreen/Maps/DesertLantern_Motel'):raise RuntimeError('Map save failed')
(root/'Saved/EvelynDinerBuild.json').write_text(json.dumps({'references':['diner.jpg','diner inside.jpg'],'meshes':list(meshes),'entranceClearWidthCm':240,'style':['blue-green clapboard','red trim','chrome fascia','arched sign','burgundy tufted booths','checker floor','amber pendants','jukebox'],'bounds':str(bounds)},indent=2))
