# Evergreen Ventures opening asset readiness

Checked on 2026-12-15 in UE 5.8.4.

Project: `C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone\EvergreenVentures.uproject`

## Present in the project

- Ellie assembled MetaHuman: `/Game/MetaHumans/Ellie/BP_Ellie`
- Walter assembled MetaHuman: `/Game/MetaHumans/Dean/BP_Dean`; its body mesh is `/Game/MetaHumans/Dean/Body/SKM_Walter_BodyMesh`. The Blueprint retains its existing “Dean” package name.
- MetaHuman character data: `/Game/Evergreen/Narrative/Characters/MetaHumans/MH_WalterBennett`
- Existing Game Animation Sample source project: `C:\Users\elain\Documents\Unreal Projects\GameAnimationSample\GameAnimationSample.uproject`
- Migrated GASP locomotion clips: `/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Relaxed_Stand_Idle_Loop`, `/Game/Characters/UEFN_Mannequin/Animations/Walk/M_Relaxed_Walk_Loop_F`, `/Game/Characters/UEFN_Mannequin/Animations/Run/M_Relaxed_Run_Loop_F`
- Retargeting assets: `/Game/Blueprints/RetargetedCharacters/ABP_EvergreenMetaHumanRetarget` and `/Game/MetaHumans/Common/Common/Rigs/RTG_UEFN_to_Metahuman_nrw`
- Main map: `/Game/Evergreen/Maps/DesertLantern_Motel`
- Opening sequence: `/Game/Evergreen/Narrative/Sequences/LS_ChapterOneArrival`
- Opening radio, vehicle ambience, and score: `/Game/Evergreen/Narrative/Audio/SW_RadioBroadcast`, `/Game/Evergreen/Narrative/Audio/SW_OpeningVehicleAmbience`, `/Game/Evergreen/Narrative/Audio/SW_OpeningScore`
- Existing Walter voice clips and source WAVs are in `/Game/Evergreen/Narrative/Audio` and `Content/Evergreen/Narrative/SourceAudio`.
- Existing concrete sneaker footsteps are under `/Game/Audio/Foley/SoundWaves/Sneaker/Concrete`.
- UE 5.8 installation includes the Fab plugin and MetaHuman Animator plugin. The project enables the `MetaHuman` plugin that contains MetaHuman Animator, as well as `MetaHumanCharacter`.
- The opening sequence contains five Cine Camera Actors and a Sequencer camera-cut track. Existing opening sound assets are `/Game/Evergreen/Narrative/Audio/SW_RadioBroadcast`, `/Game/Evergreen/Narrative/Audio/SW_OpeningVehicleAmbience`, and `/Game/Evergreen/Narrative/Audio/SW_OpeningScore`.
- Qwen3-TTS VoiceDesign is installed locally. Nine regenerated Walter lines are in `/Game/Evergreen/Narrative/Audio/SW_Walter_greeting`, `SW_Walter_family_history`, `SW_Walter_response_0` through `SW_Walter_response_3`, `SW_Walter_handover`, `SW_Walter_reception_intro`, and `SW_Walter_ledger_clue`. Their source WAVs are in `Content/Evergreen/Narrative/SourceAudio`; the original source WAVs are backed up in `Saved/Backups/WalterVoiceBeforeQwen`. The new 24 kHz clips were loudness matched to the prior source mix and reimported with their existing SoundWave references preserved. Reimport results are in `Saved/QwenWalter/reimport.log`.
- MetaHuman Creator Core Data for UE 5.8 was not found in the installed component manifests or local content folders. This is separate from the MetaHuman plugins and the already assembled Ellie/Walter project assets. To install it, close Unreal projects, then in Epic Games Launcher open **Unreal Engine > Library > UE 5.8 > Options**, check **MetaHuman Creator Core Data**, and click **Apply**. Epic documents this process [here](https://dev.epicgames.com/documentation/metahuman/getting-started-with-metahuman-creator-in-unreal-engine?application_version=5.8).

The opening level sequence, radio, ambience, score, and route logic are already referenced from `AEvergreenReceptionGameMode`. The sequence asset contains a camera cut track bound to the five Cine Camera Actors. I removed the competing timer-based view-target changes from gameplay code so Sequencer controls the shots; the route remains a non-looping spline. The New Game flow has a visual validation gate on the opening vehicle so the story does not silently start with a primitive proxy.

A fresh UE Editor audit of `/Game/Evergreen/Maps/DesertLantern_Motel` found `LS_ChapterOneArrival`, all five tagged Cine Camera Actors (`EvergreenOpeningCamera=01` through `=05`), and the `EvergreenOpeningRoute=ChapterOne` spline actor. The sequence and scene objects are present in the map. The present player vehicle actor is `EvergreenPocVehiclePawn_0`; it has no validated project vehicle visual, so `BeginPlay` disables it and `StartReception` returns before `StartOpeningSequence()` is called. This is why New Game shows no opening scenes in the current build.

The current `AEvergreenPocVehiclePawn` is a temporary `UFloatingPawnMovement` shell, not a professional vehicle Blueprint or Chaos vehicle. The imported City Sample vehicle Blueprint and its movement/suspension setup must replace that shell for both spline-driven arrival and player control. Keep the existing player controller, camera handoff, exit interaction, and on-foot character flow around the actual vehicle pawn.

The Qwen clips pass technical checks for duration and clipping, and each reimported SoundWave duration matches its generated source. They still need an in-game listening pass for voice quality, dialogue timing, and mix against radio/music. The existing player and Walter locomotion use the migrated GASP idle/walk/run clips through the MetaHuman retarget setup; animation quality still needs a PIE review after the real vehicle is imported.

## Available in Fab but not yet imported

- [City Sample Vehicles](https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f) is free and contains 13 tuned, drivable vehicles. It is saved in the signed-in Fab library. In UE’s Fab panel, **Add to Project** opens Epic’s Fab End User License Agreement. Import is paused at that agreement until the account holder accepts it.

## Not found in the project, local Unreal projects, or Launcher VaultCache

- Full City Sample project: [City Sample UE 5.8](https://www.fab.com/listings/4898e707-7855-404b-af0e-a505ee690e68)
- City Sample Crowds: [Fab listing](https://www.fab.com/listings/903037e9-e1ac-4f41-96e8-1683c6fa7ad4)
- MetaHumans Sample: [Fab listing](https://www.fab.com/listings/0281d63e-71f7-4e07-a344-5fa721ac4d35)
- MetaHuman Crowd Sample: [Fab listing](https://www.fab.com/listings/5f481d73-afb1-4d94-ba6e-7cabf5d296fa)
- Motifect Daily Life Motion Pack: [Fab listing](https://www.fab.com/listings/bea29cd8-b9ca-47d3-87d5-acc571c39735). This free pack has 40 FBX actions including talk gestures, sitting, doors, and object handling; retargeting is required.
- Quixel Megaplants Baltic Pine: [Fab listing](https://www.fab.com/listings/a2b04e81-5075-479f-a9d2-4940022f330a). Fab marks its Procedural Vegetation Editor and Nanite Foliage requirements experimental and says experimental features are not recommended for shipping. Do not enable those project settings for the packaged build without a compatibility and performance check.
- Tileable Pine Forest Road: [Fab listing](https://www.fab.com/listings/2e64dfe5-4727-4f94-b84d-e652a426b9e6). The pack is free, but its listing describes the road mesh as low-poly; it needs a visual review before use in the realistic opening.
- No supplied City/Nature sound pack, additional forest road pack, or Daily Life animation FBXs were found locally.

## Current blocker

The actual City Sample vehicle pack has not been imported. Until that free pack is added and an actual project vehicle Blueprint/mesh is assigned and visually checked, `HasValidatedProjectVehicleVisual()` remains false and the fresh New Game opening drive remains blocked. Do not remove that safeguard or substitute primitive geometry.

## Next integration steps

1. Accept the Fab EULA in the open editor, then complete **Add to Project** for the City Sample Vehicles pack to this project.
2. Inspect the imported car Blueprints, meshes, materials, wheels, and movement dependencies. Select a sedan or SUV and adapt the existing vehicle possession/exit flow to that actual vehicle Blueprint and its movement component.
3. Retain the current player controller, route spline, Level Sequence, camera cuts, radio, ambience, and driving handoff. Validate the route and player-controlled driving with that same car.
4. Import the free Daily Life animation pack and retarget only the gestures needed for Walter’s dialogue, key handover, and reception door interaction.
5. Review Megaplants and the low-poly road pack against shipping requirements before using either in the final level.
6. Run a fresh New Game through the entire opening and motel tutorial only after the actual vehicle import and character visuals are validated.

## Current verification status

- UE 5.8.4 Editor target compiled successfully after the Sequencer camera ownership fix. One existing deprecation warning remains in `EvergreenMotelGameplayTests.cpp` for the older `APlayerController::InputKey` overload.
- The nine Walter SoundWaves were reimported and their imported durations matched the generated WAV manifest. No clipping was found in the staged clips before reimport.
- `Evergreen.Business.ReservationRules` and `Evergreen.Persistence.VersionedCampaignRoundTrip` both pass.
- `Evergreen.Motel.Milestone` fails and is not a fresh-opening validation: its harness calls `StartReception` directly without advancing the story save to Chapter One stage 2, then expects a progression transition that only occurs after that stage. It also does not play the opening Level Sequence. A real fresh New Game, continuous cinematic/tutorial playthrough, visual driving check, facial animation check, and packaged build verification remain unverified. The actual City Sample vehicle still needs to be imported before those checks; the Fab add flow is paused at Epic's Fab End User License Agreement until the account holder accepts it.
- The current map actor audit is saved as `Saved/OpeningSceneAudit.txt`.
