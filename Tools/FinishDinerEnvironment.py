"""Finish diner audio and clear independently identified roadside obstructions."""
import unreal,json
from pathlib import Path
root=Path(unreal.Paths.project_dir());world=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem);changes=[]
for a in AS.get_all_level_actors():
 p=a.get_actor_location();label=a.get_actor_label()
 if label=='Town streetlight' and ((abs(p.x-108000)<1 and abs(p.y+65600)<1) or (abs(p.x-111000)<1 and abs(p.y+80600)<1)):
  a.set_actor_location(p+unreal.Vector(750,0,0),False,False);changes.append(label+' moved beside access road')
 if label=='Riverside Hotel / CFI_Foliage' and abs(p.x-25052.243)<5 and abs(p.y-31074.151)<5:
  a.set_actor_location(p+unreal.Vector(1000,0,0),False,False);changes.append('Lodge roadside tree moved out of lane')
 if label=='Diner service counter':a.set_actor_scale3d(unreal.Vector(1,.5,1));changes.append('Counter stool aisle clearance improved')
E=unreal.EditorAssetLibrary
if not E.does_asset_exist('/Game/Evergreen/Narrative/Audio/SW_DinerMusic'):
 m=E.duplicate_asset('/Game/Evergreen/Narrative/Audio/SW_MotelFolkRadio','/Game/Evergreen/Narrative/Audio/SW_DinerMusic')
 if not m:raise RuntimeError('Diner radio asset creation failed')
 m.set_editor_property('looping',True);E.save_loaded_asset(m)
t=unreal.AssetImportTask();t.filename=str(root/'Saved/DinerAudio/DinerBell.wav');t.destination_path='/Game/Evergreen/Narrative/Audio';t.destination_name='SW_DinerBell';t.automated=True;t.save=True;t.replace_existing=True;unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
if not unreal.load_asset('/Game/Evergreen/Narrative/Audio/SW_DinerBell'):raise RuntimeError('Diner entry bell missing')
if not unreal.EvergreenMigrationEditorLibrary.build_motel_navigation():raise RuntimeError('Motel navigation build failed')
if not unreal.EvergreenMigrationEditorLibrary.build_regional_navigation():raise RuntimeError('Diner navigation build failed')
if not unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Evergreen/Maps/DesertLantern_Motel'):raise RuntimeError('Map save failed')
(root/'Saved/DinerEnvironmentFinish.json').write_text(json.dumps({'changes':changes,'audio':['DinerMusic','DinerBell']},indent=2))
