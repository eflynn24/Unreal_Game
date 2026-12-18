"""Repair original road/terrain assets and references. Remove temporary road overlays.
Regenerate with PrepareRegionGeometry.py and ModelRoadRepairs.py before running.
"""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);AT=unreal.AssetToolsHelpers.get_asset_tools();E=unreal.EditorAssetLibrary
world=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');data=json.loads((root/'Tools/RegionLayout.json').read_text());report={'removedOverlays':0,'repairedAssets':[],'missingMeshReferences':[]}
meshes={}
for n in ['RegionalAsphalt','RegionalGravel','RegionalTerrain','RegionalRoadMarking']:
 f=root/'Saved/WorldSource'/(n+'.fbx');task=unreal.AssetImportTask();task.filename=str(f);task.destination_path='/Game/Evergreen/World/Meshes';task.destination_name='SM_'+n;task.automated=True;task.save=True;task.replace_existing=True
 opts=unreal.FbxImportUI();opts.import_materials=False;opts.import_textures=False;opts.import_as_skeletal=False;opts.static_mesh_import_data.combine_meshes=True;task.options=opts;AT.import_asset_tasks([task]);m=unreal.load_asset('/Game/Evergreen/World/Meshes/SM_'+n)
 if not m:raise RuntimeError('Road import failed '+n)
 b=m.get_editor_property('body_setup');b.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE);b.set_editor_property('double_sided_geometry',True)
 path={'RegionalAsphalt':'/Game/Evergreen/Reception/Materials/MI_Asphalt','RegionalGravel':'/Game/Evergreen/World/Materials/M_Gravel','RegionalTerrain':'/Game/Evergreen/Reception/Materials/MI_Green','RegionalRoadMarking':'/Game/Evergreen/World/Materials/M_RoadMarking'}[n]
 m.set_material(0,unreal.load_asset(path));E.save_loaded_asset(m);meshes[n]=m;report['repairedAssets'].append({'name':n,'bounds':str(m.get_bounding_box()),'collision':str(b.get_editor_property('collision_trace_flag'))})
for a in list(AS.get_all_level_actors()):
 label=a.get_actor_label()
 if 'EvergreenRoadSurfaceRepair' in map(str,a.tags) or label.startswith('Chapter One asphalt'):
  AS.destroy_actor(a);report['removedOverlays']+=1
for n,m in meshes.items():
 matches=[a for a in AS.get_all_level_actors() if a.get_actor_label()==n]
 if not matches:
  a=AS.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector());a.set_actor_label(n);a.tags=[unreal.Name('EvergreenRegionGenerated')];a.set_folder_path('Region/Town');matches=[a];report['missingMeshReferences'].append(n)
 for a in matches:
  a.set_actor_location(unreal.Vector(),False,False);a.set_actor_rotation(unreal.Rotator(),False);a.set_actor_scale3d(unreal.Vector(1,1,1));c=a.static_mesh_component;c.set_static_mesh(m);c.set_collision_profile_name('BlockAll');c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION if 'Marking' in n else unreal.CollisionEnabled.QUERY_AND_PHYSICS);c.set_editor_property('can_ever_affect_navigation','Marking' not in n)
for a in AS.get_all_level_actors():
 if isinstance(a,unreal.EvergreenRegionManager):
  roads=[]
  for row in data['roads']:
   r=unreal.RegionalRoad();r.set_editor_properties({'id':unreal.Name(row['id']),'points':[unreal.Vector(*p) for p in row['points']],'width':float(row['width'])});roads.append(r)
  a.set_editor_property('roads',roads)
if not unreal.EvergreenMigrationEditorLibrary.build_regional_navigation():raise RuntimeError('Navigation rebuild failed')
if not unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Evergreen/Maps/DesertLantern_Motel'):raise RuntimeError('Map save failed')
(root/'Saved/RoadSurfaceRepair.json').write_text(json.dumps(report,indent=2))
