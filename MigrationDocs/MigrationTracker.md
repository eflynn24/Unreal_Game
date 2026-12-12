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
- [x] Preserve the current UE 5.8 project baseline on `checkpoint/ue-5.8-baseline` and publish the checkpoint branch.
- [x] Create a dedicated `migration/ue-5.9-evaluation` branch and set its descriptor association to 5.9.
- [x] Confirm UE 5.9.0 and Visual Studio 2022 17.14 / MSVC 14.44 / Windows SDK 10.0.26100.0 are installed.
- [x] Generate UE 5.9 project files and compile Editor and Game targets in the Windows-local test mirror.
- [~] Editor startup, PIE, animation sample, SaveGame runtime, and Win64 packaging remain pending; UE 5.9 is not yet promoted to production.
- [ ] Create a temporary test map, verify no input means no movement, test camera collision/zoom/drag and SaveGame round-trip.

## Phase 3 — Asset transfer

- [x] Create Unity GUID-aware asset inventory script and a Unity Editor scene hierarchy/transform/material/mesh/Avatar/Terrain metadata exporter.
- [ ] Run the Unity exporter and save scene interchange plus runtime business registry/roads.
- [ ] Export source meshes/material maps/terrain/character animations in the transfer matrix.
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
