import json, unreal
MAP = '/Game/Evergreen/Maps/DesertLantern_Motel'
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world: raise RuntimeError('Could not load map')
rows=[]
for actor in ACTORS.get_all_level_actors():
    label=actor.get_actor_label()
    tags=[str(t) for t in actor.get_editor_property('tags')]
    cls=actor.get_class().get_name()
    if ('TargetPoint' in cls or any(k in label.lower() for k in ('parking','arrival','sign','walter','motel entrance','guest parking')) or any(k in t.lower() for t in tags for k in ('objective','arrival','parking','walter'))):
        p=actor.get_actor_location()
        rows.append({'label':label,'class':cls,'tags':tags,'location':[p.x,p.y,p.z],'folder':str(actor.get_folder_path())})
p=unreal.Paths.project_saved_dir()+'OpeningActors.json'
with open(p,'w',encoding='utf8') as f: json.dump(rows,f,indent=2)
unreal.log('Wrote opening actor inventory: '+p)
