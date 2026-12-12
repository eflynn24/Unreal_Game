# Export the Unity scene and regional registry data

Copy `UnrealMigrationExporter.cs` into the Unity project's `Assets/Editor/` folder, allow Unity to compile it, then choose **Evergreen Migration → Export Scene Interchange JSON**. Alternatively, call `DesertLantern.Migration.UnrealMigrationExporter.ExportAllScenes()` from a Unity batch-mode execute method. Set `EVERGREEN_MIGRATION_EXPORT_DIR` to override its default output directory; otherwise it writes to the sibling `Unreal_Game/MigrationData/` directory.

The JSON includes serialized scene actors and parent IDs, world transforms, prefab/mesh/material/Avatar/Terrain references, build-list flags, plus the runtime `RegionalWorldLocations` business registry, road polylines, and district bounds. The registry is read by reflection so this Editor-only tool does not change the Unity runtime API. If reflection fails, check `worldRegistryExportError` in the JSON/log and do not treat the map export as complete.

Then convert the coordinates for UE:

```bash
python3 Tools/ConvertUnitySceneInterchange.py \
  MigrationData/unity-scene-interchange.json \
  MigrationData/unity-scene-interchange-ue.json
```

Transforms are metadata only. Import meshes/material maps separately, review source licenses, and verify rotations and unit conversion against a known motel object in the Unreal editor before importing the full region.
