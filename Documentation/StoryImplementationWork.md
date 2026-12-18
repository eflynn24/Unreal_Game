# Implementation work in progress

User explicitly requested implementing StorySpecification.md in the game before publishing. Keep the existing GitHub release a draft until the rebuilt game includes the story and is verified. Original GitHub objective remains: upload the Unreal executable/full files to eflynn24/Unreal_Game and update its README.

## Workspace and build

- This workspace is now Unreal only. Unity folder and exports were deleted at user request. Full Unreal Source/Config/Content (15 GB) came from C:/Users/elain/UnrealBuild/EvergreenVentures-ReceptionMilestone.
- Windows-native mirror: /mnt/c/Users/elain/UnrealBuild/EvergreenVentures-ReceptionMilestone. Modify source here in the shared workspace, then sync changed files to that mirror for compiling/cooking. The previous source files matched.
- Engine C:/Program Files/Epic Games/UE_5.8, verified 5.8.4.
- /tmp/package-evergreen-unreal.ps1 invokes BuildCookRun Development Win64 with motel/reception maps, iterate, pak, prereqs, nodebuginfo, archive to C:/Users/elain/UnrealBuild/Evergreen-Unreal-20261217. Previous build succeeded and isolated native headless smoke loaded motel/exited 0.
- The previous regional integration build blockers were corrected using saved tutorial flags instead of removed enum stages/callbacks, SetActorScale3D spelling, and a timed SetStorySubtitle method. Those fixes are in both workspace and mirror.
- OpenWorld.CallAndPersistence passed. OpenWorld.RoadsAndEntrances failed: 2526 road surface gaps, 5 obstructions, diner/supply entry nav failures. Story driving requires investigating/fixing actual geometry, not loosening tests.

## GitHub release work (paused for story)

- Repo https://github.com/eflynn24/Unreal_Game.git, main. Explicit user authorization to publish .exe and README.
- Clean isolated checkout: /tmp/evergreen-github-release-20261217, origin is the requested Unreal_Game repo. Current workspace .git still points to older Game-Project repo, so DO NOT push it accidentally.
- Local checkout commit 8e85609 adds README download section and Tools/Download-EvergreenVentures.cmd. NOT pushed yet. Remote main b9b5b6999263c3225126259aed206a432911b95c.
- Draft/prerelease exists: ID 487174742, tag unreal-windows-2026-12-17, target main. It is not public. Old assets should be replaced after rebuilding story.
- GitHub per-asset limit <2 GiB. Previous ZIP 3,312,554,219 bytes, split into .001 (1,887,436,800) and .002 (1,425,117,419). Files under Builds/GitHubRelease. Upload process for old .001 was terminated (PID 37579); .002 and small assets already uploaded. Tool session 18399 may need final polling.
- Assets uploaded: .002, EvergreenVentures.exe bootstrap, Download-EvergreenVentures.cmd, BUILD-NOTES.md, validation.json, checksums.json. None should be published as the final new-story build.
- Setup script downloads/verifies parts, joins ZIP, uses Windows tar.exe for Zip64 extraction, installs to LocalAppData/EvergreenVentures/Unreal-20261217, creates shortcut unless existing, launches. Tested through actual .cmd on Windows with real parts; hashes/join/extraction passed, test disabled launch/shortcut via EVERGREEN_SETUP_NO_LAUNCH and EVERGREEN_SETUP_NO_SHORTCUT. After rebuilding MUST regenerate baked part/ZIP checksums in script, checksums.json, release notes/validation, and README.
- Test installed old game under Windows LocalAppData; temp test duplicate parts and joined ZIP were removed; cached two parts remain under Windows Temp/EvergreenUnreal-20261217-download. New parts must have different hashes and replace caches safely (script validates).

## Existing story systems to extend

Latest steering: user explicitly requested designing/implementing Evelyn's Diner from `diner.jpg` and `diner inside.jpg`; both exist at the workspace root and have been viewed. Exterior is blue-green clapboard/red trim/chrome fascia/red neon/arched red+cya signage/brick plinth. Interior dark wood paneling/red tufted booths/wood tables/red-ivory checker floor/amber pendants/landscape art/plants/jukebox/coffee+pie. See DinerDesign.md. Must include this design in the same story build before publishing.

Implementation begun: new Public/EvergreenStoryTypes.h (saved FEvergreenStoryProgress and mission enum), Public/EvergreenStoryRules.h, Private/EvergreenStoryRules.cpp; campaign save now has UPROPERTY Story. Static mission/evidence/decision rules added but NOT yet connected to region/game UI or built/tested. No native mirror sync of these new files yet. Need continue implementation, not just document plan.

- AEvergreenRegionManager has dialogue state, interaction distance/line-of-sight, map and journal, routing, schedules, diner NPCs. WorldLines() table in Private/EvergreenWorldDialogue.inl is generated from Tools/WorldDialogue.json and currently refers to Emily Carter. Replace user-facing canon with Daniel Ward; don't play obsolete Emily recordings under new subtitles.
- UEvergreenCampaignSave has saved narrative fields, business records, current minute, tutorial milestones, completed Sophie choice, phone state, current dialogue/line, visited places, evidence list. Extend with explicit new story/decision fields and migration-safe defaults; preserve old fields needed by saves.
- Current post-tutorial phone requires 90 seconds of independent play and an actual independent transaction. Existing Homecoming/operations/Sophie systems are already present. Mission labels must match the user table.
- Existing region dialogue has phone -> invitation, Evelyn topic menu, Claire questions/stance/request/decision, archive and Walter followup. RegionWidget supports up to 7 choices, keyboard/click, scrolling.
- Business subsystem provides PostBusinessTransaction, RegisterBusiness, FindBusiness, GetPropertyCatalog, SaveCampaign; choices must affect actual money/business ownership and be replay-safe.
- Need persistent envelope/key, Daniel registration/maintenance/payment documents, Walter refusal, next-day Adrian arrival/offer, first revelation choices, Evelyn acquisition outcomes with schedules/economy/relationships, industrial interview evidence incl Walter, Chapter Three investor/property opportunities, Noah's decision, Walter admission, hush payments, Claire article choices, public-testimony evidence/location unlocks, nuanced ending.
- Existing automated tests include ChapterOne.BackgroundServicesAndChoices; OpenWorld.CallAndPersistence/RoadsAndEntrances; Journey.PostTutorialToDiner; Acceptance.MotelToDiner; Refinement.FreshTutorial/Persistence; Operations workflows. Run targeted meaningful new story/save/finance tests, fix baseline physical journey blockers as necessary, then build/smoke/package/upload and publish only after new requested story is implemented.
