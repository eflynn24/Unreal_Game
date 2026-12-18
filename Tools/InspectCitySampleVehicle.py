import unreal
from pathlib import Path
out=[]
def log(*x): out.append(' '.join(str(v) for v in x))
unreal.EditorLevelLibrary.load_level('/Game/Evergreen/Maps/DesertLantern_Motel')
cl=unreal.load_class(None,'/Game/CitySampleVehicles/vehicle02_Car/BP_vehicle02_Car.BP_vehicle02_Car_C')
actor=unreal.EditorLevelLibrary.spawn_actor_from_class(cl,unreal.Vector(-100000,-100000,20000),unreal.Rotator())
try:
 log('SPAWN',actor,actor.get_class().get_path_name())
 comps=actor.get_components_by_class(unreal.ActorComponent); log('COMPONENT_COUNT',len(comps))
 for c in comps:
  log('COMP',c.get_name(),c.get_class().get_path_name())
  if isinstance(c,unreal.SkeletalMeshComponent):
   try:
    m=c.get_skeletal_mesh_asset(); log(' SKELETAL',m.get_path_name() if m else None,'sim',c.is_simulating_physics())
   except Exception as e: log(' SKELETALERR',repr(e))
  if isinstance(c,unreal.ChaosVehicleMovementComponent):
   try: log(' VEHICLE',c.get_num_wheels(),c.get_class().get_path_name())
   except Exception as e: log(' VEHICLEERR',repr(e))
  if isinstance(c,unreal.SpringArmComponent): log(' ARM',c.get_target_arm_length())
  if isinstance(c,unreal.CameraComponent): log(' CAMERA')
 log('MESHAPI',actor.get_mesh().get_path_name())
 log('MOVEAPI',actor.get_vehicle_movement_component().get_path_name())
except Exception as e: log('ERROR',repr(e))
finally:
 if actor: actor.destroy_actor(); log('DESTROYED_TEMP')
Path(r'C:/Users/elain/UnrealBuild/EvergreenVentures-ReceptionMilestone/Saved/CitySampleVehicleInspection.txt').write_text('\n'.join(out),encoding='utf-8')
