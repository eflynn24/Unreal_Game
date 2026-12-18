# Windows Unreal build — 2026-12-17

Source: the current EvergreenVentures-ReceptionMilestone Unreal Engine 5.8 project, copied into this workspace with its complete Content, Config, Source, and Build files.

The previous Unity project, Unity Windows export, Unity WebGL files, and terminal/browser prototypes were removed from this workspace. Reference artwork was retained under Reference.

The regional integration now uses the saved tutorial completion and Claire conversation flags in place of obsolete tutorial enum values and callbacks. The missing timed subtitle callback and actor scale API spelling were corrected.

Validation: Unreal Editor and Windows game compilation completed. Evergreen.OpenWorld.CallAndPersistence passed. Evergreen.OpenWorld.RoadsAndEntrances failed: the regional road surface has gaps and obstructions, and diner/supply-store entrances fail navigation checks. Full rendered gameplay and a continuous completed tutorial have not been verified.

The Windows download is a development test build. See MotelOperationsTestBuild.md for the existing gameplay limitations.

Packaging completed successfully. The packaged Unreal Engine 5.8.4 player loaded `/Game/Evergreen/Maps/DesertLantern_Motel` and exited with code 0 in an isolated headless startup test.
