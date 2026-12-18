# Open-world pass — in progress, not packaged

The user requested the motel-to-diner acceptance sequence, then asked to open the game. Opened the existing `Builds/MotelOperations-20261216/Windows/EvergreenVentures.exe` and selected it in Windows Explorer. This packaged build predates the town expansion. Do not replace or disrupt that running game while the user is testing it.

## Implemented in source/assets

- Region manager, shared road graph, shortest-path routing, interactive regional map/journal, minimap roads and route, optional waypoint, conversation overlay and cameras.
- Delayed reception telephone event requires 90 seconds of independent control and a business transaction; four response branches, resumable phone state independent of other conversations, once-only completion, optional diner meeting, archived-record interaction after the call.
- Original fixed synthetic Claire/Evelyn dialogue, full supplied telephone exchange and invitation, original ring effect, dialogue ducking; 36 matching audio-driven facial animations imported.
- Original imported opening car retains Chaos controls. Added early forward-axis calibration, headlights/brake/reverse emissive parameters and lights, camera smoothing/zoom, saved condition/headlights and map parking guard.
- Existing motel preserved. New continuous road/terrain meshes, diner and supply store interiors, business shells, homes, mill, instanced forest. Recovered 1693 original Riverside Hotel static actors from the existing two-hotel source map using original meshes/materials; attached to lodge spur.
- Distinct editable and assembled Claire (Grace preset) and Evelyn (Etta preset), facial rigs and source textures generated through installed MetaHuman Creator services. Rendered assembly successfully produced the baked textures, body, face and fitted wardrobe meshes. Character validation JSON confirms shared compatible MetaHuman base skeletons. Native guest identity selection now loads their own Blueprints.
- Recurring post-tutorial guest scheduling and service delegation added in source. Cleaner has a separate persisted room target so a new guest assignment cannot overwrite cleaning's target.

## Latest validation and exact pending state

Editor build 9 passed: `/tmp/evergreen-world-build9.log`. New native source compiles, including journey automation. No complete tutorial or road journey has passed this iteration. No new playable package or uninterrupted completed recording exists yet.

`Evergreen.OpenWorld.CallAndPersistence` passed. The latest road test (Saved/OpenWorldRulesReport) still reports 27 surface checks and 5 obstructions. Diner and supply-store pedestrian entrance checks passed after fixing FBX handedness, source pivots and triangle winding. The 27 surface findings were the original approach asphalt's actual +10 cm elevation compared with graph Z=0; remaining blockers were a streetlight placed on the east-street junction and the misaligned approach to the preserved hotel.

**Changes prepared after that test, not yet imported into the saved level:** `Tools/PrepareRegionGeometry.py` now uses the original approach's +10 cm grade with a smooth forest transition, connects garage/service and fuel routes, and approaches Riverside along the original two-hotel road alignment. `Tools/BuildRegionalTown.py` skips the junction streetlight. Recovery now preserves source collision modes. Geometry/FBX regenerated successfully after these changes. Run `Tools/FinishRegionalAssets.py` in a commandlet to import/save these final changes, then rerun `Saved/RunWorldRules.ps1` and inspect actual errors.

**MetaHuman cleanup prepared, not yet reassembled:** initial wardrobe addition appended to the preset's existing multi-selection, producing duplicate outfit components. `Tools/AssembleTownMetaHumans.py` now uses `set_single_slot_selection` and sets Evelyn's hair Whiteness. Run `Saved/AssembleTownInEditor.ps1` after the user has finished testing; it opens its own rendered editor and quits afterward. Do not use NullRHI: Texture Graph baking produces incomplete assets there. Then run `Tools/InspectNewTownCharacters.py` again and inspect characters in rendered play. Current assembled characters have baked assets but still have the earlier duplicate outfit selection.

Avoid simultaneous editors that read and write the same map/assets: the earlier parallel assembly and world import hit Windows sharing violations. Complete all asset mutations sequentially before playtesting.

## Validation tools

- `Saved/RunWorldRules.ps1`: focused routing, real road collision/entry, call/persistence checks.
- `Saved/RunWorldJourney.ps1`: rendered `Evergreen.Journey.PostTutorialToDiner` fixture, explicitly does not certify the tutorial. Uses real supply ordering/receipt, waits for delayed call, plays dialogue, enters actual sedan, drives with Chaos inputs, parks, walks into diner, meets both characters. Driver in `EvergreenOpenWorldJourneyDriver.h` needs actual runtime validation/tuning.
- Full continuous acceptance test: `Evergreen.Acceptance.MotelToDiner`, through the existing fresh tutorial then the same journey driver. Existing tutorial regression updated for background cleaning, final Walter and Sophie before free roam. It still follows the prior first-guest order; manual luggage before hiring and the expanded Sophie exchange are not implemented.
- `Tools/RecordRefinementWindow.ps1` / `RecordLoopback.py` can capture rendered play. Do not present existing partial footage as completed acceptance evidence.

## Remaining broader scope

No general town traffic system, additional ambient pedestrians, full day/night/weather cycle, fuel/repair/food transactions or property-ownership expansion was implemented this pass. Other businesses are foundational exteriors. The map UI, camera framing, new wardrobe deformation/LODs and drive need rendered review. Bellhop's previously reported deformation has not been verified or fixed by the new character work.

Backups: `Saved/Backups/OpenWorldPass/source-config-tools.tgz` and `DesertLantern_Motel.umap`. Existing stable packaged build remains available. No commits or resets made.
