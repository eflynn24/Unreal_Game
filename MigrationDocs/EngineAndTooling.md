# Engine and toolchain evaluation

## Branch purpose

This branch evaluates UE 5.9.0 without changing the UE 5.8 baseline on `main`. A rollback checkpoint is published at `checkpoint/ue-5.8-baseline`. The production association must not move to 5.9 until the motel slice passes editor, PIE, and packaged-build checks. The active motel migration should continue on the 5.8.4 implementation branch while this compatibility work remains isolated.

## UE 5.9 result so far

- Installed engine: `C:\Program Files\Epic Games\UE_5.9`.
- Project descriptor association: `5.9`; target defaults: `BuildSettingsVersion.V8`.
- Visual Studio: 2022 `17.14.37930.15`; compiler toolchain `14.44.35207`; Windows SDK `10.0.26100.0` (also `10.0.22621.0`).
- UBT generated `.sln` and `.slnx` successfully from the NTFS mirror at `C:\Users\elain\UnrealBuild\EvergreenVentures`.
- `EvergreenVenturesEditor Win64 Development` and `EvergreenVentures Win64 Development` compiled successfully in that mirror.
- The UBT/Editor operation failed when generating solution metadata directly under the WSL UNC path (`\\wsl.localhost\...`) with `StgCreateDocfile`; use an NTFS working copy for Unreal Editor and synchronize through Git.
- This only establishes C++ and target compatibility. Editor startup, PIE, SaveGame round-trip, Win64 package, and visual/gameplay parity remain unverified.
- UBT reported an engine Fab plugin dependency warning (`FabToolset`/`ToolsetRegistry`); project compilation still succeeded and the project does not directly depend on Fab.

## Sample and plugin compatibility

| Item | UE 5.9 evidence | Migration decision |
| --- | --- | --- |
| Enhanced Input | Project C++ compiled with the plugin enabled. | Keep for the desktop character input foundation. |
| Chaos Vehicles | Project C++ compiled with the plugin enabled. | Keep for the shared player/AI vehicle layer; vehicle behavior still needs PIE validation. |
| PCG | Plugin is enabled in the descriptor; no project content uses it yet. | Use selectively for forest/city dressing after motel placement import. |
| Game Animation Sample | Epic's UE 5.9 documentation covers the sample; Fab listing describes its Motion Matching locomotion and 500+ mannequin-retargetable clips. Its latest announced content update targets 5.8. | Download/open separately and record its actual descriptor, plugin list, license, and PIE result before migrating any assets. Do not copy the sample city. |
| MetaHuman | MetaHuman is native in UE 5.8+; creator, animator, and RigLogic plugin manifests exist in the installed 5.9 engine. UAF/creator support includes experimental features. | Evaluate for important story/NPC characters only after comparing against the existing caretaker identity and browser/performance budget. Core data and plugin requirements still need verification in the installed project. |
| City Sample | Epic's City Sample and City Sample PCG documentation are published in the UE 5.9 docs. | Use as a technical reference; do not import the complete high-cost city into this smaller county. Confirm its Fab package version and dependencies in a separate copy before reuse. |
| Unreal MCP / Codex | UE 5.9 embeds an experimental local HTTP MCP server and documents Codex as a compatible client. The editor can generate a Codex client config. | Investigate only in a local development project. Keep MCP out of runtime builds; inspect enabled toolsets, endpoint scope, and file changes before using asset-editing tools. |
| WebAssembly/WebGPU | UE 5.9 documents a built-in experimental Wasm target for code projects. | Future browser test path only. Requires emsdk `6.0.10`, Git, supported browsers/WebGPU, and separate memory/performance checks. Native Win64 remains the acceptance target. |

## Decision gate

Promote UE 5.9 only after the project opens cleanly, the actual motel test map plays, input/camera and SaveGame checks pass, the sample and required plugins are understood, and a packaged Win64 build launches. Keep the UE 5.8.4 checkpoint and implementation branch intact as the fallback. Do not let this branch block source audit, exporter/importer work, or the Desert Lantern vertical slice.

## References

- [UE 5.9 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes)
- [UE 5.9 project file generation](https://dev.epicgames.com/documentation/unreal-engine/managing-game-code-in-unreal-engine)
- [UE 5.9 C++ project compilation](https://dev.epicgames.com/documentation/en-us/unreal-engine/compiling-game-projects-in-unreal-engine-using-cplusplus)
- [UE 5.9 Game Animation Sample documentation](https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine)
- [Game Animation Sample on Fab](https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016)
- [MetaHuman plugins overview](https://dev.epicgames.com/documentation/metahuman/plugins-overview)
- [City Sample documentation](https://dev.epicgames.com/documentation/unreal-engine/city-sample-project-unreal-engine-demonstration)
- [Unreal MCP in Editor](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor)
- [Packaging a UE 5.9 WebAssembly project](https://dev.epicgames.com/documentation/unreal-engine/packaging-your-project-for-webassembly)
