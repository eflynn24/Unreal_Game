# Evergreen Ventures — Unreal Engine migration

This is a **separate Unreal project**. The original Unity project and its GitHub repository remain the reference implementation and are not replaced by this repository.

## Current state

- Unreal project: `EvergreenVentures.uproject` (native C++ project, Win64 target, Unreal Engine 5.8 association).
- C++ foundation: third-person input/camera shell and versioned portfolio save subsystem.
- UE 5.8.4 Editor and Game targets compile in a Windows-local mirror; Editor startup/map check succeeded with no map-check warnings. Play In Editor and packaged behavior are still pending.
- Migration tools: asset and gameplay inventory generators, isolated Unity export-copy helper, Unity scene/runtime-world exporter, coordinate converter, and Unreal Editor placement importer.
- Migration data: 889 Unity assets inventoried with Unity GUIDs, candidate transfer actions, and license review notes.
- Content and gameplay: not yet imported or playable. Unity Editor 6.0.23f1 was not found on the computer, so actual Unity scene export and runtime capture remain blocked until it is installed or its executable path is supplied.

## Engine selection

This migration branch targets the **UE 5.8 line** (`EngineAssociation: 5.8`), verified against UE 5.8.4. UE 5.9.0 remains isolated in `migration/ue-5.9-evaluation`; do not let that evaluation block the motel migration. See `MigrationDocs/EngineAndTooling.md`.

## Open on Windows

1. Use Unreal Engine **5.8.4** and a Windows-local NTFS checkout; the WSL UNC path cannot write UBT solution metadata.
2. Generate Visual Studio project files from the `.uproject`.
3. Build `EvergreenVenturesEditor` in Development Editor / Win64, then open the `.uproject` in Unreal Editor.
4. Keep generated developer maps isolated; reconstruct the motel from the Unity scene export rather than replacing it with a generic environment.

The project currently has no `.umap` or content assets, so a successful editor build alone will not constitute the motel vertical slice. Migration acceptance and the next checkpoints are in `MigrationDocs/MigrationTracker.md`.

## Preserve the Unity reference

The original checkout was snapshotted at commit `788b54dde58dd2c2e45f3c5dd87eca35fbf15102`, including its dirty worktree, repository history, project builds, latest local WebGL build, and active PlayerPrefs save. The separate backup folder includes `MIGRATION_BASELINE.md` with restore notes.

Unity remains authoritative until equivalent behavior is verified in the Unreal vertical slice. Do not delete or rewrite the Unity repository as part of this migration.
