# UE migration tracker

Status key: **Done** = evidence/artifact exists; **In progress** = groundwork exists but acceptance is incomplete; **Pending** = not started; **Blocked** = requires an unavailable installed engine/editor or source decision. A scaffold or compile is not treated as a completed migration.

## Phase 1 — Preserve and audit Unity

- [x] Copy full Unity repository worktree and `.git` history to `/home/elaina/Backups/Hotel Simulator UE Migration 2026-12-12/workspace/`.
- [x] Verify copied and active Git HEAD both equal `788b54dde58dd2c2e45f3c5dd87eca35fbf15102`.
- [x] Preserve existing repository build directories and the latest 104 MB local WebGL output.
- [x] Copy active Linux PlayerPrefs, which holds the `county.portfolio.v2` save and settings.
- [x] Inventory 889 Unity assets with GUIDs and formats; enumerate the 13 scenes, 133 scripts, package manifest, build scene list and source asset credit docs.
- [x] Document current domain architecture, stable IDs, save storage and reported regressions in this folder.
- [~] License audit: existing per-asset credits were found; source-by-source review is still required before each asset is distributed.
- [!] Windows PlayerPrefs and browser local-storage saves are device/profile-specific and were not present in the Unity workspace or active Linux PlayerPrefs path. Export them from any other machine/profile before switching its build.

## Phase 2 — Separate Unreal foundation

- [x] Create `EvergreenVentures.uproject` as a distinct UE project for repository `eflynn24/Unreal_Game`.
- [x] Push the project scaffold to the new repository's `main` branch; leave the Unity GitHub repository unchanged.
- [x] Configure Win64-oriented C++ module, Enhanced Input, camera spring arm, movement input dead zone, scroll zoom, right-drag orbit and focus-loss input clearing in the scaffold.
- [x] Add a versioned `USaveGame` portfolio record foundation with stable business IDs and property/employee/reservation/vehicle/incident records.
- [x] Preserve/publish `checkpoint/ue-5.8-baseline`; the original Unity repo and its remote remain unchanged.
- [x] Confirm UE 5.8.4 and 5.9.0 installs, VS 2022 17.14 / MSVC 14.44, and Windows SDK 10.0.22621.0.
- [x] Set both 5.8.4 targets to `BuildSettingsVersion.V7`, the version UBT recommends for this engine.
- [x] Generate UE 5.8.4 Win64 project files and compile Editor + Game targets in a Windows-local NTFS mirror.
- [x] Keep UE 5.9 in the separate `migration/ue-5.9-evaluation` branch; both targets compile there, but PIE and packaged behavior remain unverified.
- [ ] Open UE 5.8.4 Editor, create a developer-only test map, validate PIE input/camera and SaveGame round-trip.
- [x] Launch UE 5.8.4 from the Windows-local project mirror; editor initialization completed in 5.85 s and the transient `Untitled_1` map check reported 0 errors / 0 warnings. This is editor-startup validation only; no saved map or PIE session has been created.

## Phase 3 — Asset transfer

- [x] Create Unity GUID-aware asset inventory script and a Unity Editor scene hierarchy/transform/material/mesh/Avatar/Terrain metadata exporter.
- [x] Expand Unity source audit to 133 C# files, 13 scenes (8 build-enabled), system dependencies, functionality parity, and economy rules.
- [x] Add disposable Unity export-copy helper so the original repo/worktree is never modified by adding the Editor exporter.
- [x] Extend exporter with loaded Play Mode snapshots, component/collider/light data, local/world transforms, source asset copies with hashes, generated-mesh OBJ fallback, material metadata, terrain height/alphamap data, and runtime world registry capture.
- [x] Add a UE Editor Python placement importer with stable source ID tags and scene-scoped reimport cleanup.
- [ ] Install/open Unity 6.0.23f1 Editor in the disposable NTFS export copy, compile the exporter, and save serialized scene interchange plus runtime business registry/roads. Unity Editor executable is not currently installed at the standard Unity Hub paths.
- [ ] Run ForestMotel in Play Mode and capture runtime-generated world geometry after its builders finish.
- [ ] Run the UE importer on that real export; verify a known motel object, source assets, materials, collision, and terrain before full scene transfer.
- [ ] Export original source materials/textures/terrain/character animations in the transfer matrix, then complete asset-level credit/license review.
- [ ] Complete attribution mapping and ensure all source licenses permit UE transfer and planned redistribution.
- [ ] Import motel architecture, rooms, reception, furniture, roads, vehicles, forest, caretaker, guests, staff and audio.
- [ ] Reconstruct material instances, collision and LODs; compare transfer with Unity capture.

## Phase 4 — Desert Lantern vertical slice

- [ ] Rebuild the MotelExterior and ForestMotel play spaces from exported placements and source assets.
- [ ] Preserve identifiable motel architecture, nearby forest, parking, guest rooms and reception flow.
- [ ] Recreate the motel as a fully accessible, explorable first playable property.
- [ ] Keep the Unity source/build playable as behavior and visual reference until UE acceptance passes.

## Phase 5 — Character and vehicles

- [ ] Evaluate the licensed 5.8 Game Animation Sample in isolation; capture plugin/dependency matrix.
- [ ] Import caretaker source character, verify skeleton proportions, retarget locomotion and seated clips, validate hands/torso/ground contact.
- [ ] Implement Character Movement, stable third-person/first-person camera modes, foot IK and workstation input reset.
- [ ] Implement shared player/AI vehicle controller, vehicle enter/exit, seated driver alignment, collision, lights and persistent parking.
- [ ] Record front/rear/side movement plus vehicle-seat checks in editor.

## Phase 6 — Motel gameplay systems

- [ ] Port reservations, check-in/out, room readiness, finances, inventory, supply delivery, laundry, guest requests and valet.
- [ ] Port hiring, roles, wages, shifts, employee physical tasks and offscreen simulation.
- [ ] Port event-based tutorial with two guests, bellhop first, housekeeper automation, loan options and no-fail restrictions.
- [ ] Port one-time crime decisions, physical police dispatch/arrival, security, evidence and persistent outcomes.
- [ ] Verify SaveGame migration from copied Unity PlayerPrefs with schema/version guards.

## Phase 7 — County/world and user interfaces

- [ ] Build the eight districts around the authoritative location registry and connected road graph.
- [ ] Create compact circular mini-map and actual-geography county map, map filters, waypoint routes and entry/parking destinations.
- [ ] Build charcoal/forest-green UMG HUD, simplified front desk, responsive settings, tutorial guide, portfolio and financial UI.
- [ ] Add World Partition/streaming only after the single-property travel/save regression passes.

## Phase 8 — Multi-business / city simulation

- [ ] Generalize data-driven ownership, staff, inventory, finances, suppliers, customers, tasks and schedules.
- [ ] Migrate budget hotel, Evergreen Lodge & Suites, upscale hotel, district shells and businesses from Unity's persistent identifiers.
- [ ] Add lightweight offscreen operations and persistent customer/reputation/crime history.

## Phase 9 — Narrative foundation

- [ ] Add chapter/mission/dialogue/relationship/story-flag framework after the main narrative direction is defined. Do not write a fixed storyline as part of technical migration.

## Phase 10 — Packaging and validation

- [ ] PIE checks for player input, movement, camera, motel interactions, AI pathing, vehicles, crime/police, tutorial and saves.
- [ ] Visual comparison to Unity source for motel, forest, character, hotel rooms and interactions.
- [ ] Build and launch native Windows Development and Shipping packages on Windows.
- [ ] Capture before/after screenshots and gameplay recordings, and record engine, plugin, device and package versions.
- [ ] Keep each migrated feature mapped to its Unity acceptance test and mark incompatible features with explicit disposition.
