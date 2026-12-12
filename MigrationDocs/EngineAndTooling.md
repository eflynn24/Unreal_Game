# Engine and toolchain decision

## Selected baseline

Target UE 5.8.4 / Win64. The `.uproject` engine association is `5.8`, which is the launcher/editor association rather than a pin to a hotfix build. When installed, verify the editor reports 5.8.4 before opening the project.

Epic announced UE 5.9 on December 10, 2026. It adds rendering, worldbuilding, animation, AI workflow, and browser-target features; some of the new features are Experimental. Since the target is a **native Windows desktop build**, browser packaging is not a migration requirement. The 5.9 release is too new to use as the baseline before checking this project's plugin and sample compatibility. 5.8.4 was released as a hotfix on October 20, 2026, and the Game Animation Sample is available on the 5.8 line.

Sources:

- [UE 5.9 release announcement](https://www.unrealengine.com/news/unreal-engine-5-9-is-now-available)
- [UE 5.8.4 hotfix notes](https://forums.unrealengine.com/t/5-8-4-hotfix-released/2842775)
- [Game Animation Sample documentation for UE 5.8](https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine?lang=en-US)
- [Epic's Game Animation Sample listing](https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016)

## Machine audit

- Epic Games Launcher is installed and running on the Windows host.
- No `UE_5.8.4` or `UnrealEditor.exe` installation was found under `C:\Program Files\Epic Games` during the initial audit. The installed Epic products include RealityScan and Twinmotion, not Unreal Editor.
- The project was pushed to `eflynn24/Unreal_Game` on `main` (checkpoint `64573d52`). The Unity GitHub repository was not changed.
- Git LFS is not installed in the current WSL environment. `.gitattributes` marks Unreal binary/source assets for LFS; install and configure Git LFS before adding those files.
- The Windows project can be created in this repository. Editor compile, PIE, sample-project integration, and Win64 packaging require the Launcher install to finish first.
- Install UE 5.8.4 with **Windows**, **Visual Studio integration**, and core editor components. Do not add Android, iOS, Linux or server targets for this desktop vertical slice.
- Required Windows build tools: Visual Studio 2022, C++ desktop development, Game development with C++, Windows 10/11 SDK, and .NET SDK versions requested by the selected engine.

## Plugin plan

Enabled in the project descriptor: Enhanced Input, Chaos Vehicles, and PCG. Module dependencies currently include UMG, AI Module, Navigation System, and Chaos Vehicles.

Verify these components against the installed 5.8.4 build before authoring content:

- World Partition and Landscape are engine systems; use them for county streaming after the motel slice is stable.
- Chaos Vehicles is required for player and valet vehicles; keep one shared vehicle pawn/controller model.
- AI Navigation is required for customers, employees, security and law enforcement.
- The 5.8 Game Animation Sample should be obtained through the authorized Epic/Fab account, opened as a separate sample, and evaluated before migrating its relevant animation assets/graphs. Do not copy its entire sample city or replace the caretaker identity without review.
- IK Rig, IK Retargeter, Control Rig, Motion Matching/Pose Search and MetaHuman features must be verified against the sample's actual 5.8 plugin manifest. Do not enable guessed plugin names in the production descriptor.
- No marketplace/Fab content has been downloaded or added to this repository yet.
