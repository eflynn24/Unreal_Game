# Evelyn's Diner and Town Infrastructure

Active user milestone: finish the physical environment and vehicle traversal before
additional narrative chapters. Keep publication paused until gameplay verification.

Acceptance: Sophie decision; immediate Claire call before third independent guest;
Walter family/inheritance conversation and envelope; original player car; continuous
roads to town; park/exit; real diner doorway; Evelyn introduction; Claire's five
responses; exploration or return to Room 107. Required NPCs must stay available.

Diner requires reference-based exterior/interior, booths, counter, kitchen, storage,
restrooms, office, signage, parking, lights, audio, real doors, navigation, seating and
interaction points. Preserve ownership/management compatibility.

Verification must include rendered gameplay screenshots, both hotels/town/diner road
continuity, low/high-speed travel in both directions, collision, access, objectives,
dialogue and persistence. Record failures candidly; geometry-only tests do not
constitute a completed playable milestone.

Investigation: baseline saved level contained no usable RegionalAsphalt or
RegionalGravel mesh actors, although the mesh assets existed. RegionalRoadMarking
remained collidable over the missing surface. Terrain protruded onto the lodge
road and the residential route crossed Pine Hollow home 2. Temporary cube road
repairs were removed (1,088 actors including old segmented approach pieces).
Current repair regenerates and welds the original road assets from one canonical
layout, restores mesh references, disables marking collision, adds pavement depth,
carves matching terrain, moves the residential route clear, and connects parking
accesses to the routing graph. Gameplay tests still required.

## Current implementation and verification notes

Current editable Windows project:
`C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone\EvergreenVentures.uproject`.
The old packaged build under Evergreen-Unreal-20261217 predates this milestone.
Do not identify that executable as the updated diner build.

- Original regional mesh references restored; 17 connected roads/access routes;
  welded pavement with 45 cm depth. Temporary overlapping road cubes removed.
  Gravel now fills the entire 5 m terrain cutout, graded to the forest floor.
- Road rule tests passed before the final shoulder widening. Both simple and
  complex traces sample both lanes; road centers are checked for sedan clearance.
- Diner has original reference-based shell, clapboard/red trim/chrome/roof sign,
  checker flooring, tufted booths, central tables, counter, jukebox, pendants,
  back-of-house kitchen, storage, office and restrooms, hinged doors and parking.
  Framed artwork faces the room; the entry bell is physically mounted overhead.
- Eight omitted shared Evelyn/Claire MetaHuman assets were restored from the
  installed engine using RepairDinerCharacterDependencies.py. Rendered skin and
  clothing were verified; runtime grooms now explicitly use authored hair cards.
- Diner-only gameplay test passed at 03:54 UTC: physical entry, automatic Evelyn
  recognition, walking from counter, player seating, envelope, Claire approaching,
  request choices, and an isolated disk save/load. Subsequent visual/furniture
  refinements require the final repeated diner test.
- Campaign schema 7 saves IntroGuestCheckIns/IntroGuestCheckOuts. Claire requires
  exactly two of each plus Sophie/final handover; both automatic and manual third
  arrivals/check-ins are blocked until the call finishes. Older completed tutorial
  saves are migrated without clearing money/reservations. Call selects diner waypoint.
- Walter remains available outside reception until giving the envelope. Evelyn
  and Claire remain available for their active introduction even after normal hours.
- Full Sophie-to-diner journey is still being verified. Early runs exposed test
  navigation targets too close to furniture/counter, then a parking exit trajectory
  that clipped the porch. These are not successful full-journey runs.
- Vehicle unlock restores automatic transmission/reverse-as-brake and CCD after
  cinematic physics recreation. Current vehicle test backs away from the porch,
  turns in the existing paved turnout, then drives the authored road network.
- Active targeted test: Evergreen.Journey.VehicleDeparture. Native GUI test apps
  detach from PowerShell; a completed shell session does not mean the game finished.
  Inspect Saved/Logs/MilestoneGameplay.log and the exported test report.

Still required before calling the milestone complete: successful vehicle departure
and low/high-speed travel, full Sophie → call → envelope → car → diner → Claire →
return sequence, final rendered screenshots, back-room accessibility checks, final
regression checks, rebuilt Windows package and a precise updated executable path.
Keep the existing GitHub release draft while this verification is incomplete.
