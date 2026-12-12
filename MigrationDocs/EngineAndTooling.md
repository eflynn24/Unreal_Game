# Engine and toolchain baseline

## Production migration branch

The production migration line stays on the UE 5.8 branch, which resolves to the installed **UE 5.8.4** hotfix. `EvergreenVentures.uproject` uses the launcher association `5.8`; both targets use `BuildSettingsVersion.V7`, as recommended by UE 5.8.4 UBT. The published rollback checkpoint is `checkpoint/ue-5.8-baseline`.

## Verified local environment

- UE 5.8.4: `C:\Program Files\Epic Games\UE_5.8`; `Build.version` changelist `58902052`.
- UE 5.9.0: `C:\Program Files\Epic Games\UE_5.9`; changelist `61469031`. It is isolated on `migration/ue-5.9-evaluation`.
- Visual Studio 2022 `17.14.37930.15`, MSVC `14.44.35207`.
- Windows SDK `10.0.22621.0` was selected by UE 5.8.4; `10.0.26100.0` is also installed.
- UBT generated the UE 5.8 project files and compiled both `EvergreenVenturesEditor Win64 Development` and `EvergreenVentures Win64 Development` from `C:\Users\elain\UnrealBuild\EvergreenVentures58`.
- UE 5.8.4 editor startup was exercised headlessly against that NTFS mirror. The log reports engine version `5.8.4-58902052`, editor startup in 5.85 s, and a transient empty-map check with 0 errors / 0 warnings. `-quit` did not terminate the editor process within the 25 s guard, so this is startup/map-check evidence only, not PIE or shutdown evidence.
- UE 5.9 Editor and Game targets also compiled in its separate local mirror. This is compatibility evidence only; that branch is not promoted.
- Generating project files under the WSL UNC checkout fails while writing Windows OLE solution metadata (`StgCreateDocfile`). Run the Windows editor and UBT from an NTFS checkout. Keep the Unreal repository and authoritative Git history in this workspace; synchronize through Git rather than editing the WSL path from Editor.
- Project files report that Visual Studio 2022 cannot load .NET 10 automation projects. UBT still builds the C++ game and editor targets using the installed VS 2022 MSVC toolchain. Keep the editor build as the source of truth; do not attempt to build engine automation C# projects in VS 2022.

## Plugin and sample audit

| System | Evidence | Status and migration choice |
| --- | --- | --- |
| Enhanced Input | Plugin manifest exists in UE 5.8.4 and the project Editor/Game targets compiled with it enabled. | Keep for native keyboard/mouse input. |
| Chaos Vehicles | Plugin manifest exists; project targets compile with the dependency. | Use for one shared player/AI vehicle system; driving behavior still needs PIE validation. |
| PCG | Plugin manifest exists and is enabled in the descriptor. | Use selectively for forest dressing after importing the actual world placement data. |
| MetaHuman / RigLogic | MetaHuman Animator, Character, and RigLogic plugin manifests exist in UE 5.8.4. Epic describes MetaHuman as native from 5.8. | Verify installed MetaHuman Core Data and assembly requirements before evaluation. Keep the caretaker's existing identity as the reference; UAF-specific features are experimental. |
| Model Context Protocol | The experimental ModelContextProtocol plugin manifest is present in UE 5.8.4. UE 5.9's official MCP docs explicitly list Codex as a compatible local HTTP client. | Optional editor-only workflow; the 5.9 evaluation will check Codex config generation and available toolsets. Do not include editor MCP in packaged builds or use asset-writing tools without reviewing resulting diffs. |
| Game Animation Sample | Epic's current sample material documents the UE 5.8 update; the listing offers motion-matched locomotion and 500+ UE mannequin-retargetable animations. | Download/open as a separate project, check its descriptor, dependencies, license, and PIE behavior, then migrate only needed assets/graphs. The sample is not yet downloaded. |
| City Sample | Epic provides current City Sample / PCG documentation; the sample package itself has not been downloaded. | Use as a reference for traffic, crowds, and procedural city systems. Avoid importing the full high-cost sample city into Evergreen County. Check the actual Fab engine version before opening. |
| Browser target | UE 5.9 has experimental WebAssembly/WebGPU support for code projects; it requires the specified Emscripten SDK and browser GPU support. | Separate future experiment. Native Win64 is the current acceptance build; the Unity WebGL build remains preserved as the reference. |

## Validation still required

The project remains a code scaffold without imported gameplay content or a saved motel map. Next, create an isolated developer test map, verify PIE input/camera and SaveGame behavior, then export/import the actual Unity motel scene. Do not replace production motel architecture with the test map. The UE 5.9 branch still needs the same editor, PIE, package, and sample checks before any production decision. Unity Editor 6.0.23f1 is not installed at the standard Hub paths found on this computer, so Unity-side exporter compilation and runtime scene capture await that editor installation or its exact executable path.

## References

- [UE 5.8.4 hotfix release](https://forums.unrealengine.com/t/5-8-4-hotfix-released/2842775)
- [Game Animation Sample update for UE 5.8](https://www.unrealengine.com/tech-blog/download-the-latest-game-animation-sample-project-now-updated-for-ue-5-8)
- [Game Animation Sample listing](https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016)
- [MetaHuman plugin overview](https://dev.epicgames.com/documentation/metahuman/plugins-overview)
- [City Sample documentation](https://dev.epicgames.com/documentation/unreal-engine/city-sample-project-unreal-engine-demonstration)
- [UE 5.9 Unreal MCP documentation](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor)
- [UE 5.9 WebAssembly packaging](https://dev.epicgames.com/documentation/unreal-engine/packaging-your-project-for-webassembly)
