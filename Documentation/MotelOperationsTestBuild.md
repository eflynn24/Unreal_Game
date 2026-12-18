# Evergreen Ventures 0.2.0 — test build

Launch `Play_Evergreen_MotelOperations.cmd` from the project folder, or run `Builds/MotelOperations-20261216/Windows/EvergreenVentures.exe`. Select **New game** to test the tutorial. This is an incremental test build; the full Chapter One milestone is unfinished.

Controls: WASD moves/drives, mouse looks, E interacts/enters/exits, Space brakes, S reverses, V changes walking perspective, and F10 opens separate music, dialogue, environment and effects controls.

## Latest patch

- Assigning the housekeeper advances to reviewing finances while the employee continues the physical cleaning task. The room stays dirty until cleaning actually finishes; reviewing finances does not clear the employee task.
- Walter remains scheduled on the property until his required final conversation is complete. His final eight-line conversation introduces Sophie. The replacement recordings and matching audio-driven facial animations were imported successfully.
- The second arrival no longer requests the mystery room; it uses Adrian's existing consistent voice reference. The early optional mystery-room discussion and ledger interaction are gated off pending the later investigation.
- Sophie waits outside Room 104 after Walter's introduction. The five accommodation choices record trust, accommodation, employment and repayment terms. Completing her decision ends the tutorial instead of restarting it. Repayment terms are saved, but daily repayment collection is not implemented.

The existing environments, opening, imported drivable protagonist car, physical reservation-linked luggage, service requests, inventory, cart cleaning, employee services, finances and spatial audio remain included.

## Validation and limits

- Updated Windows packaging completed successfully. The packaged executable passed an isolated headless startup/quit smoke check (exit code 0). This does not validate rendered gameplay.

- Editor compilation and `Evergreen.ChapterOne.BackgroundServicesAndChoices` passed. The test checks finances during an active cleaning assignment, all five Sophie outcomes, and serialization of trust and repayment terms.
- Nine replacement dialogue recordings and their facial-animation assets imported with zero errors or warnings. Delivery and visual lip sync still need human review.
- Previous focused car-control, inventory/finance and physical NPC stair tests passed. These are focused checks, not proof of a complete tutorial playthrough.
- The full New Game regression has not passed; the earlier run ended during arrival. No uninterrupted completed tutorial recording is available. `Evidence/Refinement/Opening-progress.mp4` is partial progress only.
- Bellhop clothing/hands still require inspection and validation during movement, luggage handling and LOD changes. The existing outfit pose change is not a verified resolution of the reported deformation.
- Adrian, Nora and Sophie still reuse an existing appearance. The second customer's distinct MetaHuman replacement is pending. A separate imported travel bag was not found.
- Disk save/load during active employee tasks and the complete tutorial require hands-on validation. Voice auditions are in `Evidence/Refinement/VoiceAuditions/index.html`.

## Still pending

The tutorial retains the earlier first-arrival order: hiring the bellhop comes before the first guest and manual cleaning follows the two stays. The requested manual luggage lesson before hiring is not yet implemented. Sophie's full expanded conversation and optional questions, the delayed Claire telephone scene, recurring independent arrivals, journal/map, and town introductions are also pending. The new saved telephone flag is only preparation; it does not implement a telephone scene.

The prior build remains in `Builds/TutorialRefinement-20261215` for comparison. Backups are documented in `RefinementStatus.md`.
