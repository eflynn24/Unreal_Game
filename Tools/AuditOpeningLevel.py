import os
import unreal

project_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
output_path = os.path.join(project_dir, "Saved", "OpeningSceneAudit.txt")
lines = []

actors = unreal.EditorLevelLibrary.get_all_level_actors()
lines.append(f"Current world: {unreal.EditorLevelLibrary.get_editor_world().get_path_name()}")
lines.append(f"Actor count: {len(actors)}")
for actor in actors:
    cls = actor.get_class().get_name()
    tags = [str(tag) for tag in actor.tags]
    name = actor.get_actor_label()
    relevant = "CineCamera" in cls or any("EvergreenOpening" in tag or "EvergreenVehicle" in tag for tag in tags)
    if relevant:
        loc = actor.get_actor_location()
        rot = actor.get_actor_rotation()
        lines.append(f"ACTOR {cls} label={name!r} name={actor.get_name()!r} tags={tags} loc={loc} rot={rot}")

sequence_path = "/Game/Evergreen/Narrative/Sequences/LS_ChapterOneArrival"
sequence = unreal.load_asset(sequence_path)
lines.append(f"Sequence load: {sequence_path} -> {sequence}")
if sequence:
    try:
        movie_scene = sequence.get_movie_scene()
        lines.append(f"MovieScene: {movie_scene} duration={movie_scene.get_playback_range()} display_rate={movie_scene.get_display_rate()}")
        for binding in movie_scene.get_bindings():
            lines.append(f"BINDING {binding.get_name()} id={binding.get_id()} tracks={[track.get_class().get_name() for track in binding.get_tracks()]}")
        for track in movie_scene.get_tracks():
            lines.append(f"MASTER_TRACK {track.get_class().get_name()} {track.get_name()}")
    except Exception as exc:
        lines.append(f"SEQUENCE_API_ERROR {type(exc).__name__}: {exc}")

with open(output_path, "w", encoding="utf-8") as output:
    output.write("\n".join(lines) + "\n")
unreal.log("Opening scene audit written to " + output_path)
