import json
import unreal

MAP = "/Game/Evergreen/Maps/DesertLantern_Motel"
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

world = unreal.EditorLoadingAndSavingUtils.load_map(MAP)
if not world:
    raise RuntimeError("Could not load " + MAP)

rows = []
for actor in ACTORS.get_all_level_actors():
    label = actor.get_actor_label()
    tags = [str(tag) for tag in actor.get_editor_property("tags")]
    if any(token in (label + " " + " ".join(tags)).lower() for token in
           ("vehicle", "car", "sedan", "playerstart", "road", "sign", "desk", "cart", "door")):
        loc = actor.get_actor_location()
        rows.append({"label": label, "class": actor.get_class().get_name(), "tags": tags,
                     "location": [loc.x, loc.y, loc.z], "folder": str(actor.get_folder_path())})

path = unreal.Paths.project_saved_dir() + "MotelMapActors.json"
with open(path, "w", encoding="utf-8") as handle:
    json.dump({"map": MAP, "actorCount": len(ACTORS.get_all_level_actors()), "matches": rows}, handle, indent=2)
unreal.log("Wrote motel actor inventory to " + path)
