# Export the Unity scene and regional registry data

Copy `UnrealMigrationExporter.cs` into the Unity project's `Assets/Editor/` folder, allow Unity to compile it, then choose **Evergreen Migration → Export Scene Interchange JSON**. Alternatively, call `DesertLantern.Migration.UnrealMigrationExporter.ExportAllScenes()` from a Unity batch-mode execute method. Set `EVERGREEN_MIGRATION_EXPORT_DIR` to override its default output directory; otherwise it writes to the sibling `Unreal_Game/MigrationData/` directory.

To keep the original Unity repository untouched, prepare a disposable NTFS copy (from WSL) with:

```bash
python3 Tools/PrepareUnityExportCopy.py \
  '/home/elaina/Code/Game Project/Desert Lantern Unity' \
  --destination-parent /mnt/c/Users/elain/UnrealBuild
```

Open the printed `UnityExportCopy_*` project in Unity Hub using the source project's Unity 6.0.23f1 editor. The helper excludes `.git`, Library/cache, local settings, and build output, but copies source assets and the current worktree. It injects the exporter only into that disposable copy. Set `EVERGREEN_MIGRATION_EXPORT_DIR` in the Unity process to a Windows/NTFS output directory shared with the UE mirror if the default sibling path is not convenient.

The v2 JSON includes scene actors, parent GlobalObjectIds, persistent hierarchy paths, local and world transforms, prefab/mesh/material/Avatar/Terrain references, collider/rigidbody/light metadata, build-list flags, and the runtime `RegionalWorldLocations` business registry, road polylines, and district bounds. Transferable source model, image, audio, and font files referenced by captured renderers are copied to `source-assets/` and recorded with GUIDs and SHA-256 values. Unity `.mat`, `.asset`, and shader files remain references; they are not portable UE assets. Runtime-created mesh data without a transferable source model is emitted as deduplicated, generated OBJ geometry under `generated-meshes/` in Unreal axes and centimeters. Its generated placement still comes from the JSON transforms.

The registry is read by reflection so this Editor-only tool does not change the Unity runtime API. If reflection fails, check `worldRegistryExportError` in the JSON/log and do not treat the map export as complete. The OBJ fallback preserves vertices, normals, UVs, and submesh groups; it does not include a Unity material conversion. Review winding, texture UV orientation, collision, and lighting in UE.

## Capture procedural world geometry

Serialized scene export alone is insufficient for `ForestMotel`: the motel, hotel, props, and much of the forest are created by runtime scripts. In the Unity Editor, open the `ForestMotel` scene and enter Play Mode. Wait for the motel and forest builders to finish, then choose **Evergreen Migration → Capture Loaded Play Mode World**. The resulting `unity-playmode-world-interchange.json` contains all currently loaded scene hierarchies and component metadata. Runtime `GetInstanceID()` values only identify objects within that capture; use source asset GUIDs and Unity GlobalObjectIds for persistent reimport identity. Capture separate scenes/properties independently rather than dumping an entire generated county into one import.

Then convert the coordinates for UE:

```bash
python3 Tools/ConvertUnitySceneInterchange.py \
  MigrationData/unity-scene-interchange.json \
  MigrationData/unity-scene-interchange-ue.json
```

Transforms and assets are metadata until imported. Review source licenses, then verify rotations, pivots, units, materials, and collisions against a known motel object in the Unreal editor before importing the full region. Keep the raw Unity source assets and scene export outside the shipped Unreal content until per-asset transfer rights are checked.

## Unreal placement importer

Convert the source JSON with `Tools/ConvertUnitySceneInterchange.py`, copy the export directory to the Windows-local Unreal checkout, enable the Editor-only Python Script and Editor Scripting Utilities plugins, and run `Tools/UnrealEditorSceneImporter.py` from the UE Python console. Set `EVERGREEN_UNITY_SCENE_JSON` to the converted JSON and `EVERGREEN_UNITY_EXPORT_ROOT` to its companion asset directory. The default filter imports only `Assets/Scenes/ForestMotel.unity`; set `EVERGREEN_SCENE_FILTER` explicitly for another scene.

The importer replaces only its tagged scene actors and retains the Unity IDs in actor tags. It imports referenced source FBX/OBJ and image assets and places meshes at converted world transforms, attaching source hierarchy where possible. This first pass is deliberately not called gameplay or visual parity: Unity materials/shaders, landscape creation from raw height/weight maps, collider reconstruction, skeletal animation, scripts, lighting equivalence, runtime object behavior, and road-aware routing still require separate import/integration work and validation. Review `unity-import-report.csv` after each run.
