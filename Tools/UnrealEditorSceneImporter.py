"""Import a converted Unity scene interchange JSON into the current Unreal level.

Run inside Unreal Editor with PythonScriptPlugin and EditorScriptingUtilities enabled.
Set EVERGREEN_UNITY_SCENE_JSON to a file produced by ConvertUnitySceneInterchange.py,
and optionally EVERGREEN_SCENE_FILTER=Assets/Scenes/ForestMotel.unity. The importer is
idempotent for stable Unity GlobalObjectIds: it replaces only actors carrying the same
Unity import tag. Runtime-only instance IDs are intentionally scoped to one capture.
"""

from __future__ import annotations

import csv
import json
import math
import os
from pathlib import Path

import unreal


SUPPORTED_EXTENSIONS = {".fbx", ".obj", ".png", ".jpg", ".jpeg", ".tga", ".tif", ".tiff", ".wav", ".mp3", ".ogg"}
CONTENT_ROOT = "/Game/Migration/UnitySource"
GENERATED_ROOT = "/Game/Migration/Generated"
REPORT_NAME = "unity-import-report.csv"


def safe_name(value: str) -> str:
    return "".join(char if char.isalnum() or char in "_-" else "_" for char in value)


def ensure_content_directory(path: str) -> None:
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def record_tag(global_id: str, scene_path: str, hierarchy_path: str, capture_id: int) -> str:
    if global_id:
        return "UnityGlobalObjectId=" + global_id
    return "UnityCaptureObject=" + "|".join((scene_path, hierarchy_path, str(capture_id)))


def actor_tags(actor) -> set[str]:
    return {str(tag) for tag in actor.get_editor_property("tags")}


def import_file(asset_tools, source_file: Path, destination_path: str):
    ensure_content_directory(destination_path)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source_file))
    task.set_editor_property("destination_path", destination_path)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    asset_tools.import_asset_tasks([task])
    paths = list(task.get_editor_property("imported_object_paths") or [])
    loaded = [unreal.load_asset(path) for path in paths]
    return [(path, asset) for path, asset in zip(paths, loaded) if asset]


def import_assets(document: dict, export_root: Path, scene_records: list[dict]) -> tuple[dict[str, str], list[dict[str, str]]]:
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    asset_path_to_mesh: dict[str, str] = {}
    report: list[dict[str, str]] = []
    used_paths: set[str] = set()
    used_generated: set[str] = set()
    used_materials: set[str] = set()
    for scene in scene_records:
        for actor in scene.get("actors", []):
            used_paths.update(value for value in (
                actor.get("meshAssetPath", ""), actor.get("prefabSourcePath", ""),
                actor.get("avatarAssetPath", ""), actor.get("terrainDataAssetPath", ""),
            ) if value)
            used_paths.update(value for value in actor.get("materialAssetPaths", []) if value)
            for component in actor.get("componentRecords", []):
                value = component.get("sharedMeshAssetPath", "")
                if value:
                    used_paths.add(value)
            generated = actor.get("generatedMeshExportPath", "")
            if generated:
                used_generated.add(generated)
            used_materials.update(value for value in actor.get("materialAssetPaths", []) if value)
    for material in document.get("materials", []):
        if material.get("assetPath") in used_materials:
            used_paths.update(texture.get("assetPath", "") for texture in material.get("textures", []) if texture.get("assetPath"))

    source_assets = [record for record in document.get("sourceAssets", []) if record.get("assetPath") in used_paths]
    files: list[tuple[str, Path, str]] = []
    for record in source_assets:
        if not record.get("copied"):
            report.append({"kind": "source-asset", "source": record.get("assetPath", ""), "result": "metadata-only / not copied"})
            continue
        relative = record.get("exportedRelativePath", "")
        source = export_root / relative
        extension = source.suffix.lower()
        if not source.exists() or extension not in SUPPORTED_EXTENSIONS:
            report.append({"kind": "source-asset", "source": str(source), "result": "missing or unsupported; retained in source export"})
            continue
        relative_dir = Path(relative).parent
        destination = CONTENT_ROOT + ("/" + relative_dir.as_posix() if str(relative_dir) != "." else "")
        files.append((record.get("assetPath", ""), source, destination))

    for generated in used_generated:
        source = export_root / generated
        if source.exists():
            files.append(("generated:" + generated, source, GENERATED_ROOT + "/Meshes"))

    for source_key, source, destination in files:
        try:
            imported = import_file(asset_tools, source, destination)
            static_meshes = [(path, asset) for path, asset in imported if isinstance(asset, unreal.StaticMesh)]
            if static_meshes:
                asset_path_to_mesh[source_key] = static_meshes[0][0]
            report.append({"kind": "asset", "source": source_key, "result": "imported " + ",".join(path for path, _ in imported)})
        except Exception as error:
            report.append({"kind": "asset", "source": source_key, "result": "ERROR " + repr(error)})
    return asset_path_to_mesh, report


def select_mesh_path(actor_record: dict, asset_map: dict[str, str]) -> str:
    generated = actor_record.get("generatedMeshExportPath", "")
    if generated and "generated:" + generated in asset_map:
        return asset_map["generated:" + generated]
    source_path = actor_record.get("meshAssetPath", "")
    return asset_map.get(source_path, "")


def make_transform(actor_record: dict):
    location = actor_record.get("unrealWorldPositionCm", {})
    rotation = actor_record.get("unrealWorldRotation", {})
    scale = actor_record.get("unrealWorldScale", {})
    quat = (
        float(rotation.get("x", 0.0)), float(rotation.get("y", 0.0)),
        float(rotation.get("z", 0.0)), float(rotation.get("w", 1.0)),
    )
    # qUE has already had the Unity-to-Unreal basis change applied. Convert it to
    # UE's pitch(Y), yaw(Z), roll(X) order for the editor spawn API.
    x, y, z, w = quat
    sin_pitch = max(-1.0, min(1.0, 2.0 * (w * y - z * x)))
    pitch = math.asin(sin_pitch)
    yaw = math.atan2(2.0 * (w * z + x * y), 1.0 - 2.0 * (y * y + z * z))
    roll = math.atan2(2.0 * (w * x + y * z), 1.0 - 2.0 * (x * x + y * y))
    degrees = 57.29577951308232
    unreal_rotation = unreal.Rotator(pitch=float(pitch) * degrees, yaw=float(yaw) * degrees, roll=float(roll) * degrees)
    unreal_location = unreal.Vector(float(location.get("x", 0)), float(location.get("y", 0)), float(location.get("z", 0)))
    unreal_scale = unreal.Vector(float(scale.get("x", 1)), float(scale.get("y", 1)), float(scale.get("z", 1)))
    return unreal_location, unreal_rotation, unreal_scale


def replace_tagged_actor(subsystem, actors_by_tag: dict[str, object], tag: str, label: str,
                         transform, mesh_path: str, parent_id: str, scene_path: str):
    existing = actors_by_tag.get(tag)
    if existing:
        subsystem.destroy_actor(existing)
    location, rotation, scale = transform
    if mesh_path:
        actor = subsystem.spawn_actor_from_class(unreal.StaticMeshActor, location, rotation)
        component = actor.get_component_by_class(unreal.StaticMeshComponent)
        component.set_static_mesh(unreal.load_asset(mesh_path))
    else:
        actor = subsystem.spawn_actor_from_class(unreal.Actor, location, rotation)
    actor.set_actor_scale3d(scale)
    actor.set_actor_label(label, mark_dirty=False)
    tags = list(actor.get_editor_property("tags"))
    tags.append(unreal.Name(tag))
    tags.append(unreal.Name("UnityImportedScene=" + scene_path))
    if parent_id:
        tags.append(unreal.Name("UnityParentGlobalObjectId=" + parent_id))
    actor.set_editor_property("tags", tags)
    return actor


def attach_preserving_world(child, parent) -> None:
    rule = unreal.AttachmentRule.KEEP_WORLD
    try:
        child.attach_to_actor(parent, socket_name="", location_rule=rule,
                              rotation_rule=rule, scale_rule=rule, weld_simulated_bodies=False)
    except TypeError:
        child.attach_to_actor(parent, "", rule)


def import_scene(document: dict, scene_record: dict, asset_map: dict[str, str], report: list[dict[str, str]]) -> None:
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    scene_path = scene_record.get("scenePath", "")
    actors_by_tag = {}
    for existing in subsystem.get_all_level_actors():
        for tag in actor_tags(existing):
            if tag.startswith("UnityGlobalObjectId=") or tag.startswith("UnityCaptureObject="):
                actors_by_tag[tag] = existing

    seen: set[str] = set()
    imported_by_global_id: dict[str, object] = {}
    imported_records: list[tuple[dict, object]] = []
    for actor_record in scene_record.get("actors", []):
        tag = record_tag(actor_record.get("unityGlobalObjectId", ""), scene_path,
                         actor_record.get("hierarchyPath", actor_record.get("name", "")),
                         int(actor_record.get("captureInstanceId", 0)))
        seen.add(tag)
        mesh_path = select_mesh_path(actor_record, asset_map)
        transform = make_transform(actor_record)
        try:
            imported_actor = replace_tagged_actor(subsystem, actors_by_tag, tag,
                                                   actor_record.get("name", "UnityActor"), transform, mesh_path,
                                                   actor_record.get("parentGlobalObjectId", ""), scene_path)
            if actor_record.get("unityGlobalObjectId"):
                imported_by_global_id[actor_record["unityGlobalObjectId"]] = imported_actor
            imported_records.append((actor_record, imported_actor))
            report.append({"kind": "actor", "source": tag, "result": "placed" + (" with static mesh" if mesh_path else " as hierarchy placeholder")})
        except Exception as error:
            report.append({"kind": "actor", "source": tag, "result": "ERROR " + repr(error)})

    for actor_record, imported_actor in imported_records:
        parent = imported_by_global_id.get(actor_record.get("parentGlobalObjectId", ""))
        if parent:
            try:
                attach_preserving_world(imported_actor, parent)
            except Exception as error:
                report.append({"kind": "hierarchy", "source": actor_record.get("hierarchyPath", ""), "result": "attachment failed; world placement retained: " + repr(error)})

    # Remove stale actors from a previous import of this scene, but do not touch other
    # Unity-imported scenes or actors that have no migration tag.
    for tag, existing in actors_by_tag.items():
        if "UnityImportedScene=" + scene_path in actor_tags(existing) and tag not in seen:
            subsystem.destroy_actor(existing)


def main() -> None:
    json_path = Path(os.environ.get("EVERGREEN_UNITY_SCENE_JSON", "")).expanduser()
    if not json_path.is_file():
        raise RuntimeError("Set EVERGREEN_UNITY_SCENE_JSON to the converted interchange JSON file.")
    source = json.loads(json_path.read_text(encoding="utf-8"))
    export_root = Path(os.environ.get("EVERGREEN_UNITY_EXPORT_ROOT", str(json_path.parent))).expanduser()
    scene_filter = os.environ.get("EVERGREEN_SCENE_FILTER", "Assets/Scenes/ForestMotel.unity")
    scene_records = [scene for scene in source.get("scenes", []) if scene.get("scenePath") == scene_filter]
    if not scene_records:
        raise RuntimeError("No scene matched EVERGREEN_SCENE_FILTER=" + scene_filter)

    asset_map, report = import_assets(source, export_root, scene_records)
    for scene in scene_records:
        import_scene(source, scene, asset_map, report)
    report_path = json_path.parent / REPORT_NAME
    with report_path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=("kind", "source", "result"))
        writer.writeheader()
        writer.writerows(report)
    unreal.log("Evergreen Unity scene import finished; see " + str(report_path))


main()
