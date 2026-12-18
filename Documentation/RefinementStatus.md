# Tutorial refinement — 15 December 2026

Target: `C:/Users/elain/UnrealBuild/EvergreenVentures-ReceptionMilestone/EvergreenVentures.uproject` (UE 5.8.4).

The source, configuration and tools before this pass are archived at `/home/elaina/Backups/evergreen-refinement-20261215/source-config-tools-before.tar.gz`. The original motel map is preserved in `Saved/Backups/Refinement-20261215/DesertLantern_Motel.umap`.

## Implemented

- Ground-level reception approach avoids the staircase footprint. Recast navigation covers reception, parking, rooms and both storeys; NPCs replan blocked paths and probe a clear shoulder instead of teleporting. Arrival requires horizontal and vertical proximity. Invalid/empty routes cannot complete an objective. Operable door collision still opens normally; door leaves do not sever the pedestrian navigation graph.
- A real City Sample customer vehicle follows a parking approach before releasing its guest. The bellhop starts collection as the guest approaches reception, waits with the case if necessary, and delivers only after actual reservation check-in and room assignment.
- The original imported suitcase replaces the primitive case, with its scanned textures. Each physical case records the guest, reservation, vehicle, room and transport state. Pickup and delivery require physical proximity. Service animations adapt the imported skeleton's existing motions to carrying and cleaning.
- Housekeeping keeps its assigned cleaning job separate from visible activity phases. A room must become ready before work finishes; the cleaner then returns the cart and accepts the next dirty room.
- The same imported protagonist car retains Chaos driving after the opening. Throttle release, Chaos reverse-as-brake, wheel scaling/axles and cinematic-to-physics ownership were corrected. Exit tests floor support and capsule clearance before changing possession. Campaign saves capture the parked car transform.
- The supplied first-guest and Room 7 exchanges are duration-driven, with a distinct second-guest voice. The later Walter exchange stays ambiguous. The silent ledger note unlocks **Unfinished Business**, with a brief camera shot and control restoration. Exterior rain, evening lighting and a quiet radio accompany the return to reception.
- Six short Qwen3-TTS auditions are in `Evidence/Refinement/VoiceAuditions/index.html`. Existing dialogue recordings were preserved. Additional lines use fixed synthetic reference voices. MetaHuman Animator generated 35 facial performances from the exact production SoundWaves; runtime speech starts those animations with their recordings.

Qwen3-TTS offers local voice design and fixed-reference synthesis ([official project](https://github.com/QwenLM/Qwen3-TTS)). ElevenLabs provides expressive tags and multi-speaker dialogue ([official guide](https://elevenlabs.io/docs/overview/capabilities/text-to-dialogue)); no connected ElevenLabs service was available. The auditions use local Qwen models and do not clone a real person's voice.

## Asset limitation

Only three customized assembled MetaHumans are installed: Ellie, Dean/Walter and Hannah. The second guest, Elliot, Nora and Sophie still reuse an existing appearance. Their names and reservation/employee identities remain separate, but this does **not** meet the requested distinct-face/workwear acceptance criteria. Additional customized library paths were requested. No replacement humanoids or new primitive vehicle were generated. A separate imported travel-bag asset was not found; the physical luggage uses the original suitcase.

## Validation

`Saved/PedestrianRouteVerification.json` records complete non-partial paths for parking → reception, bellhop → vehicle, reception → Room 101 and stairs → upper rooms. The focused `Evergreen.Opening.WalterAndBellhop` test passed after the room handoff and collection-route fixes. The broader `Evergreen.Refinement.FreshTutorial` test exercises the unskipped opening, actual dialogue, both reservations, room-linked cases, checkout, autonomous housekeeping, vehicle entry/forward/reverse/braking/exit and the note. Its final outcome and recording are reported separately; a compile is not a playthrough result.

## Audition checks

All six WAV auditions were decoded and automatically transcribed in `Saved/AuditionTranscriptions.json`; their complete lines are present. This session cannot perceive the returned audio, so conversational quality has not been claimed as a listening verdict. Use the audition player to compare Walter A/B and the guest/staff directions.
