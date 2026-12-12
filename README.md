# Evergreen Ventures — Unreal Engine migration

This is a **separate Unreal project**. The original Unity project and its GitHub repository remain the reference implementation and are not replaced by this repository.

## Current state

- Unreal project: `EvergreenVentures.uproject` (native C++ project, Win64 target, Unreal Engine 5.8 association).
- C++ foundation: third-person input/camera shell and versioned portfolio save subsystem.
- Migration tools: Unity asset inventory generator and a Unity Editor scene hierarchy exporter.
- Migration data: 889 Unity assets inventoried with Unity GUIDs, candidate transfer actions, and license review notes.
- Content and gameplay: not yet imported or playable. The engine/editor must be installed to generate project files, compile, author assets/Blueprints, and validate in PIE.

## Engine selection

This project targets the **UE 5.8 line** (`EngineAssociation: 5.8`). Epic released UE 5.9 on December 10, 2026, so it is only two days old at this migration checkpoint. UE 5.8.4 is the selected starting point because it is the latest 5.8 hotfix and the Game Animation Sample has a 5.8 release. Re-evaluate the engine and plugin matrix after the first vertical slice; do not convert the project to 5.9 until it builds, runs the sample, and preserves the migration content. See `MigrationDocs/EngineAndTooling.md`.

## Open on Windows

1. Install Unreal Engine **5.8.4** through Epic Games Launcher and install Visual Studio 2022 with the C++ desktop/game workloads and Windows SDK.
2. Right-click `EvergreenVentures.uproject` and choose **Generate Visual Studio project files**.
3. Build `EvergreenVenturesEditor` in Development Editor / Win64, then open the `.uproject` in Unreal Editor.
4. Add a project map and Blueprint child classes only after the C++ target compiles cleanly.

The project currently has no `.umap` or content assets, so a successful editor build alone will not constitute the motel vertical slice. Migration acceptance and the next checkpoints are in `MigrationDocs/MigrationTracker.md`.

## Preserve the Unity reference

The original checkout was snapshotted at commit `788b54dde58dd2c2e45f3c5dd87eca35fbf15102`, including its dirty worktree, repository history, project builds, latest local WebGL build, and active PlayerPrefs save. The separate backup folder includes `MIGRATION_BASELINE.md` with restore notes.

Unity remains authoritative until equivalent behavior is verified in the Unreal vertical slice. Do not delete or rewrite the Unity repository as part of this migration.
