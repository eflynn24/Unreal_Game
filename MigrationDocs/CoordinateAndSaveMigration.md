# Coordinate, identity and save migration

## Coordinates

Unity source unit is 1 meter. Unreal world unit is 1 centimeter. The canonical placement conversion is:

```text
UE.X = Unity.Z * 100   // forward/north
UE.Y = Unity.X * 100   // right/east
UE.Z = Unity.Y * 100   // up
```

Use the same basis for terrain samples, road graph nodes, business markers, entrances, parking, character spawns and UI maps. Convert rotations with matrix conjugation using this basis, then test known north/east-facing objects. Re-export local and world transforms for static scene objects; preserve parent GlobalObjectIds and prefab source paths. Do not place map markers independently of the imported world.

For Unity Terrain, export the height array and alphamap as source data, record terrain origin and size, then build Unreal Landscape with an explicitly documented sample spacing and vertical scale. The procedural Pine Haven placement source is retained separately in the Unity project; import the placement JSON and shared prototype meshes instead of baking thousands of duplicate meshes.

## Identity mapping

Unity business identifiers are stable save keys. Preserve current hotel/property enum values and the business/district IDs from `RegionalWorldLocations` and `CityBusinessLayout`. The scene exporter keeps Unity AssetDatabase GUIDs and `GlobalObjectId`s as migration references. New Unreal IDs should use stable `FName` keys; retain the Unity GUID in a migration-only field/table until all content is mapped.

## Save data

Unity portfolio save key is `county.portfolio.v2`; legacy key `county.portfolio.v1` is upgraded by the Unity code. Each property's `MotelService` serialized state is embedded as base64 in the JSON portfolio. Vehicle records preserve vehicle/guest/property/room/parking status/pose/headlights. Crime records preserve one-time decision, state, evidence and outcome. Settings are separate PlayerPrefs values.

UE foundation uses a `USaveGame` object in a `UGameInstanceSubsystem` and a slot name with an explicit schema version. Next step: write a one-shot converter for the exact Unity JSON schema into `FBusinessPersistentRecord`, `FEmployeePersistentRecord`, `FReservationPersistentRecord`, `FVehiclePersistentRecord`, and `FIncidentPersistentRecord`; retain a raw original copy and never overwrite it on a failed conversion. The binary motel-service payload needs a Unity-side export to a readable schema; do not attempt to decode it in UE using an undocumented approximation.
