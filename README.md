# Evergreen Ventures — Unreal Engine

This workspace contains the Unreal Engine version of Evergreen Ventures. The Unity project and its builds have been removed.

The updated diner release is still being verified. The [GitHub releases page](https://github.com/eflynn24/Unreal_Game/releases) will contain the Windows download when verification is complete; the earlier draft contains an obsolete build and is not the diner update.

The current Windows build is `C:\Users\elain\UnrealBuild\Evergreen-Diner-MetaHumanFix-20261218\Windows\EvergreenVentures.exe`. Launch it with the desktop shortcut **Evergreen Ventures - Diner Update**, which keeps campaign saves in `C:\Users\elain\AppData\Local\EvergreenVentures\Saved\SaveGames`. Keep the complete `Windows` folder together; the small launcher `.exe` needs the packaged game data.

Open `EvergreenVentures.uproject` with Unreal Engine 5.8.4. The game starts in `/Game/Evergreen/Maps/DesertLantern_Motel`.

The source and content were consolidated from the current Windows ReceptionMilestone project, including its MetaHumans, vehicles, motel, regional content, and narrative assets. `Reference/` contains retained artwork and unimported Unreal assets.

For Windows compilation, use a local NTFS project directory. The current build mirror is `C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone`.

`Builds/UnrealWindows` contains an older build and is not the version receiving these changes.

The diner introduction, Claire's request, and their save/load checkpoint have passed gameplay tests. All six assembled MetaHumans pass asset-reference validation, and the repaired diner hair bindings have been inspected in gameplay. Full road traversal and the complete return journey are still under verification. See [the rendering repair notes](Documentation/MetaHumanRenderingFix.md) and [the environment milestone](Documentation/EnvironmentMilestone.md). Packaging does not establish that the entire milestone is complete.
