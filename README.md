# Evergreen Ventures — Unreal Engine migration

This is a **separate Unreal project**. The original Unity project and its GitHub repository remain the reference implementation and are not replaced by this repository.

## Current state

- Unreal project: `EvergreenVentures.uproject` (native C++ project, Win64 target; this branch is associated with UE 5.9).
- C++ foundation: third-person input/camera shell and versioned portfolio save subsystem.
- UE 5.9 Windows-local Editor and Game targets compile; this does not establish PIE or gameplay parity.
- Migration tools: Unity asset inventory generator and a Unity Editor scene hierarchy exporter.
- Migration data: 889 Unity assets inventoried with Unity GUIDs, candidate transfer actions, and license review notes.
- Content and gameplay: not yet imported or playable. The engine/editor must be installed to generate project files, compile, author assets/Blueprints, and validate in PIE.

## Engine selection

This branch is the **UE 5.9 evaluation** (`EngineAssociation: 5.9`). The rollback checkpoint `checkpoint/ue-5.8-baseline` and the ongoing 5.8.4 migration branch preserve the existing production baseline. The 5.9 Editor and Game targets compile from a Windows-local mirror, but editor startup, PIE, migrated content, and packaging are not yet verified. Keep 5.9 experimental until it passes those gates; see `MigrationDocs/EngineAndTooling.md`.

## Open on Windows

1. Use Unreal Engine **5.9.0** and a Windows-local NTFS checkout for this branch. Visual Studio 2022 17.14 and the Windows SDK are installed.
2. Right-click `EvergreenVentures.uproject` and choose **Generate Visual Studio project files**.
3. Build `EvergreenVenturesEditor` in Development Editor / Win64, then open the `.uproject` in Unreal Editor.
4. Add a project map and Blueprint child classes only after the C++ target compiles cleanly.

The project currently has no `.umap` or content assets, so a successful editor build alone will not constitute the motel vertical slice. Migration acceptance and the next checkpoints are in `MigrationDocs/MigrationTracker.md`.

## Preserve the Unity reference

The original checkout was snapshotted at commit `788b54dde58dd2c2e45f3c5dd87eca35fbf15102`, including its dirty worktree, repository history, project builds, latest local WebGL build, and active PlayerPrefs save. The separate backup folder includes `MIGRATION_BASELINE.md` with restore notes.

Unity remains authoritative until equivalent behavior is verified in the Unreal vertical slice. Do not delete or rewrite the Unity repository as part of this migration.
