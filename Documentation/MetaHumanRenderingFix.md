# MetaHuman rendering repair — 18 December 2026

The diner gameplay capture confirmed missing scalp hair and detached hairstyles. Asset loading alone had not detected these visible defects.

The assembled Evelyn Blueprint had no selected scalp groom. Claire retained the earlier bob instead of her selected straight bob. Both intended groom assets and their face-specific bindings already existed in the project. The repair now assigns those assets through the supported groom setters and waits for asynchronous binding compilation before editor validation. Assigning the editor properties while the binding was compiling caused Unreal to discard the binding, leaving floating hair in the next gameplay test.

Runtime initialization selects cards only for grooms with card geometry. Strands-only eyelashes and stubble retain their supported rendering mode. HairStrands is now an explicit project dependency, and its dynamically loaded simulation emitters are included in packaged builds.

`Tools/ValidateMetaHumanRendering.py` checks all six assembled characters in a fresh editor process: body, face, material references, scalp hair, and matching groom/face binding references. This passed for Ellie, Dean, Kellan, Hannah, Evelyn, and Claire. It does not replace gameplay screenshot inspection or packaged verification.

The corrected Windows build is being staged separately from the previous playable version. `Tools/LaunchUpdatedDiner.ps1` migrates missing saves to a stable user profile, preserves existing profile saves, updates the desktop shortcut, and opens the new build. It never selects New Game or resets the campaign.

The roads/diner milestone remains incomplete until the full driving route and return journey have passed gameplay verification. The earlier driver reached town but stopped against a streetlight while following the roadside; this remains under investigation.

The Windows package completed successfully (BuildCookRun exit code 0). The new executable opened at the main menu, and the desktop shortcut points to it. The migrated campaign file has the same SHA-256 as the previous playable build's save. Evidence is in `Evidence/MetaHumanFix-20261218/`.

Current executable: `C:\Users\elain\UnrealBuild\Evergreen-Diner-MetaHumanFix-20261218\Windows\EvergreenVentures.exe`.
