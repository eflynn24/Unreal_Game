# Unity gameplay and world audit

This audit separates source implementation from verified gameplay. The source project remains the reference implementation; a C# type, scene, or UI panel in Unity is not by itself evidence of complete or reliable behavior.

## Inventory outputs

- `MigrationData/UnityAssetInventory.csv`: 889 non-`.meta` source assets, Unity GUIDs, formats, sizes, and transfer/license review hints.
- `MigrationData/UnityScriptInventory.csv`: 133 C# files across runtime and Editor authoring/validation code. The symbol-reference column is a text scan, not a compiler dependency graph.
- `MigrationData/UnitySceneInventory.csv`: 13 scenes, scene GUIDs, serialized GameObject counts, and build settings. Eight are enabled in the Unity build list.
- `MigrationData/UnitySystemDependencies.csv`: feature-level sources, dependencies, Unity status, evidence limits, and next parity checks.
- `MigrationData/UnityGameplayParity.csv`: user-visible behavior and known regressions.
- `MigrationData/UnityEconomyAndProgression.csv`: source-backed property offers, wages, loans, rates, utilities, and upgrades.

## Unity status labels

**Implemented in source** means the domain or presentation path exists in C#; it does not imply a clean runtime experience. **Scripted checks** means the relevant Editor checks exercise a domain transition. **Partially verified** means source logic exists but one or more physical or end-to-end outcomes are not proved. **Known regression** means a reported defect remains an explicit acceptance test. **Planned** must be kept separate from these states.

`Assets/Editor/CoreGameplayChecks.cs` and `CoreGameplayChecks.Integration.cs` cover reservation lifecycle and conflicts, room turnover, guest requests and stock, cart/housekeeping tasks, staffing/payroll, route assertions, front-desk operations, vehicle arrivals, finance, demand, and renovation-to-price effects. They explicitly do not constitute a live physical playthrough; the source check also excludes police dispatch arrival. The two-guest tutorial, physical staff behavior, driving/valet maneuvers, browser behavior, and map-to-road travel require additional runtime verification.

## Property and world state found in source

Unity uses property IDs `101` Roadside Motel, `205` Riverside budget hotel, `310` Evergreen Lodge & Suites, `420` Boutique Hotel, and `550` Grand Evergreen Hotel. The boutique offer currently has a `Dashboard` layout and is not a completed playable property. Keep that difference in the migration. The property/business data and current economy rules are listed by source in `UnityEconomyAndProgression.csv`.

Eight build-enabled scenes comprise the ForestMotel start, CountyMap, and six RiversideEast scenes. The full 13-scene inventory also includes diagnostic and authoring scenes. Key motel and hotel scene YAML contains only 18–20 serialized top-level objects; `MotelWorld`, property layout classes, `PineForestRenderer`, and other runtime scripts create most of the visible world. Exporting only serialized scene files would therefore omit established architecture, rooms, furniture, forest regions, vehicles, and gameplay props.

`RegionalWorldLocations` is the source for property positions, entrances, parking points, districts, and road routes. `PropertyTravelManager` still has county/scene transition behavior, so do not carry that transition into the UE connected-world implementation. The source includes multiple district and business shells; preserve the distinction between an enterable shell and an operating business.

## Migration gates

1. Keep the original Unity project, active dirty state, repository history, builds, and raw saves read-only and recoverable.
2. Run Unity Editor export for serialized scene metadata and source asset files, then capture `ForestMotel` in Play Mode after procedural generation. The runtime capture carries current generated transforms/components and reports instance IDs separately from persistent source identifiers.
3. Transfer one representative static object and one runtime-generated object to UE; verify axis, scale, pivot, material, and collision before expanding the import.
4. Recreate the original motel from actual source placements before adding neighboring properties. Keep Unreal actor labels and tags linked to Unity `GlobalObjectId`/asset GUID so reimports update instead of duplicate.
5. Port and compare domain rules against Unity fixtures before declaring gameplay parity. Keep police arrival, revised tutorial completion, running movement, and other reported defects visible in the regression ledger.

## Known limitation

The installed UE build tools and editor are available on the Windows filesystem, but no Unity Editor executable was found at the standard Unity Hub install paths during this pass. The export tool is prepared, but the scene and runtime-generated world export cannot be produced until Unity Editor is available. Source inventories and code audits can proceed without it; visual parity and current runtime behavior cannot be established from static inspection alone.
