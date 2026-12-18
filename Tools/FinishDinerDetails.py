import unreal
world=unreal.EditorLoadingAndSavingUtils.load_map('/Game/Evergreen/Maps/DesertLantern_Motel');AS=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
for a in AS.get_all_level_actors():
 if a.get_actor_label()=='Evelyns Diner / framed landscape':
  p=a.get_actor_location();a.set_actor_rotation(unreal.Rotator(yaw=180 if p.x<108000 else 0),False);a.set_actor_scale3d(unreal.Vector(1.5,1.5,1.5))
label='Evelyns Diner / entrance bell'
if not any(a.get_actor_label()==label for a in AS.get_all_level_actors()):
 a=AS.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(108000,-67815,290),unreal.Rotator(pitch=180));a.set_actor_label(label);a.tags=[unreal.Name('EvergreenEvelynDiner')];a.set_folder_path('Region/Evelyns Diner');c=a.static_mesh_component;c.set_static_mesh(unreal.load_asset('/Game/Evergreen/Reception/Meshes/SM_ReceptionBell'));c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
if not unreal.EditorLoadingAndSavingUtils.save_map(world,'/Game/Evergreen/Maps/DesertLantern_Motel'):raise RuntimeError('Map save failed')
