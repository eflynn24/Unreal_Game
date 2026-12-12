# Asset transfer and licensing audit

`MigrationData/UnityAssetInventory.csv` is generated with `Tools/BuildUnityInventory.py`. At the checkpoint it lists **889 non-meta Unity Assets files** and their Unity GUIDs, format, size, transfer action and source-credit review hint.

## Inventory totals

- 13 Unity scenes; 10 prefabs.
- 133 C# scripts.
- 97 geometry/rig files (69 GLB, 21 FBX, 7 OBJ).
- 410 image/texture files.
- 131 materials/shaders.
- 77 data/terrain files, 5 WAV files, 2 font files, 2 animation/controller files and 9 other files.

## Transfer rules

| Unity source | UE handling |
| --- | --- |
| FBX/GLB/OBJ | Import original geometry; validate skeleton, axis, unit, pivots, tangents, LODs and collision. Use FBX for rigged/mocap content where practical. |
| Texture images | Reuse source maps; rebuild UE material graphs. Check sRGB, normal-map compression, channel packing, texture streaming and size. |
| `.mat`, ShaderLab, Built-in Render Pipeline | Recreate as UE materials/material instances. Unity shader source is not directly portable. |
| `.unity`, `.prefab`, ScriptableObject | Reconstruct as UE levels, actors, Blueprints and DataAssets using exported placement/identity data; Unity serialized files are not importable scenes. |
| TerrainData | Export heightmaps and splat/weight maps from Unity; check resolution, vertical scale, landscape section sizing and coordinate basis. |
| Animator/Animation Rigging | Rebuild Animation Blueprints/IK Rig and retarget source clips after confirming skeleton mapping and licenses. |
| C# | Port behavior to UE C++/Blueprint; keep business rules separate from UMG and actor presentation. |
| JSON | Inspect schema and stable IDs; convert business, location, route, save and placement data as explicitly versioned records. |

Canonical world conversion for placement exports: Unity coordinates are meters with +X east/right, +Y up, +Z forward/north. Convert positions to Unreal centimeters as `(UE.X, UE.Y, UE.Z) = (Unity.Z, Unity.X, Unity.Y) * 100`. Convert rotations with the corresponding basis matrix/quaternion conjugation; do not swap Euler fields. For mirrored/negative scale assets, validate winding, tangent handedness and normal maps in the UE Static Mesh Editor.

## Known source licensing

- Characters/field caretaker: attribution documents Ara 3D Gen MIT tooling and MakeHuman CC0 asset data; preserve source credits and verify each exported derivative.
- Shared CMU gait clips: source attribution is included. The source notice allows commercial product use and prohibits direct resale of the data, including converted forms; do not offer source motion as an asset pack.
- Reception and guest-room props: Poly Haven CC0 and Vinish.Dev CC BY 4.0 sources are documented in Unity's Lobby attribution and `GUEST_ROOM_ASSETS.md`; carry required attribution into the UE repository's credits.
- Exterior props: `EXTERIOR_ASSETS.md` records Vinish.Dev CC BY 4.0 and Poly Haven CC0 sources.
- Pine Haven forest: `PINE_HAVEN_ASSETS.md` records Poly Haven CC0 and source data provenance.
- June jacket has a separate CC BY credit in the character attribution.
- DejaVu fonts have a bundled license file; retain it.
- Images in the project/reference folders are not automatically game assets. Keep design references outside shipped content unless their rights and use are checked.

## Not yet cleared for transfer

The CSV uses source-document hints, not legal approval. Every distributable file needs asset-level provenance checked against the original model/texture/license. Verify the current source URL and credit text for CC BY entries. Do not transfer a model based solely on an old Unity import or a third-party conceptual reference. Keep a per-source `Credits.csv` with imported UE content before shipping.
