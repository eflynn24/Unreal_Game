# Local character and vehicle libraries

The runtime uses imported Epic character and vehicle assets. Install the libraries locally before opening the project; the public repository contains project code, authored maps, sequences, animation setup and original dialogue, rather than republishing the downloaded source libraries.

| Role | Blueprint | Source |
| --- | --- | --- |
| Protagonist and vehicle driver | `/Game/MetaHumans/Ellie/BP_Ellie` | User customized, assembled Ellie |
| Walter | `/Game/MetaHumans/Dean/BP_Dean` | User customized Walter assembly; asset naming is Dean |
| First customer, Maya | `/Game/MetaHumans/Hannah/BP_Hannah` | Supplied `MHC_Hannah.uasset`, assembled with UE Optimized High |
| Sophie, bellhop, other tutorial staff | `/Game/MetaHumans/Ellie/BP_Ellie` | Reused assembled appearance; existing NPC identities and logic stay separate |
| Player vehicle | `/Game/CitySampleVehicles/vehicle02_Car/BP_vehicle02_Car` | Epic City Sample Vehicles |
| Customer vehicle | `/Game/CitySampleVehicles/vehicle03_Car/BP_vehicle03_Car` | Epic City Sample Vehicles |
| Hidden animation source | `/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin` | Epic Game Animation Sample |

Required Fab packages:

- [City Sample Vehicles](https://www.fab.com/listings/2909157b-ddfa-4cef-a925-69dc2467021f)
- [Game Animation Sample](https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016)

Migrate the packages and their dependencies into the listed Content Browser paths. The three customized character assemblies are local user assets and must be transferred with their dependent body, face, clothing, grooms, materials and textures. Do not replace them with presets on another checkout.

`Tools/AssembleHannah.py` assembles the supplied Creator asset at `/Game/EditableCharacters/MHC_Hannah/MHC_Hannah`. Run it inside the full UE 5.8.4 Editor. Commandlets do not initialize the Texture Graph renderer and cannot complete the eye/groom texture bakes. `Tools/IntegrateCitySampleSedan.py` preserves the imported vehicle Blueprint hierarchy while connecting the existing game controls. `Tools/RestoreExteriorOpening.py` restores the complete road-to-parking sequence.

Voice generation is offline and optional for play. Committed SoundWaves contain the final performances. `Tools/GenerateConsistentDialogue.py` uses Qwen3-TTS with fixed synthetic references in `Content/Evergreen/Narrative/VoiceReferences`; `Tools/ReimportDialogueRevision.py` updates the original SoundWave paths. No speech service is contacted by the game.
