import os
import json
import unreal

PROJECT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE_DIR = os.path.join(PROJECT_DIR, "Content", "Evergreen", "Narrative", "SourceAudio")
OUTPUT_LOG = os.path.join(PROJECT_DIR, "Saved", "QwenWalter", "reimport.log")
CLIPS = (
    "Walter_greeting",
    "Walter_family_history",
    "Walter_response_0",
    "Walter_response_1",
    "Walter_response_2",
    "Walter_response_3",
    "Walter_handover",
    "Walter_reception_intro",
    "Walter_ledger_clue",
)
with open(os.path.join(PROJECT_DIR, "Saved", "QwenWalter", "manifest.json"), encoding="utf-8") as manifest_file:
    MANIFEST = json.load(manifest_file)


def write_log(message):
    unreal.log(message)
    with open(OUTPUT_LOG, "a", encoding="utf-8") as log_file:
        log_file.write(message + "\n")


with open(OUTPUT_LOG, "w", encoding="utf-8") as log_file:
    log_file.write("Reimporting Walter Qwen3-TTS SoundWaves\n")

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
tasks = []
task_by_name = {}
failed = []
for clip_name in CLIPS:
    source_path = os.path.join(SOURCE_DIR, clip_name + ".wav")
    if not os.path.isfile(source_path):
        failed.append(f"Missing source WAV: {source_path}")
        continue
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source_path)
    task.set_editor_property("destination_path", "/Game/Evergreen/Narrative/Audio")
    task.set_editor_property("destination_name", "SW_" + clip_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", False)
    task.set_editor_property("save", True)
    tasks.append(task)
    task_by_name[clip_name] = task

if not failed:
    try:
        asset_tools.import_asset_tasks(tasks)
    except Exception as error:
        failed.append(f"SoundWave batch import failed: {error}")

for clip_name, task in task_by_name.items():
    asset_path = f"/Game/Evergreen/Narrative/Audio/SW_{clip_name}"
    imported = task.get_editor_property("imported_object_paths")
    sound_wave = unreal.load_asset(asset_path)
    if not sound_wave or not imported:
        failed.append(f"SoundWave import did not update {asset_path}; imported paths={imported}")
        continue
    try:
        duration = sound_wave.get_editor_property("duration")
        if duration <= 0.0:
            failed.append(f"Imported SoundWave has no duration: {asset_path}")
            continue
        expected_duration = MANIFEST[clip_name]["seconds"]
        if abs(duration - expected_duration) > 0.08:
            failed.append(f"Duration mismatch for {asset_path}: got {duration:.2f}s, expected {expected_duration:.2f}s")
            continue
        if not unreal.EditorAssetLibrary.save_loaded_asset(sound_wave, only_if_is_dirty=False):
            failed.append(f"Could not save reimported SoundWave: {asset_path}")
            continue
        write_log(f"OK {asset_path} <- {SOURCE_DIR}/{clip_name}.wav; duration={duration:.2f}s; imported={imported}")
    except Exception as error:
        failed.append(f"Verification failed for {asset_path}: {error}")

if failed:
    for message in failed:
        write_log("ERROR " + message)
    raise RuntimeError("Walter voice reimport had failures; see " + OUTPUT_LOG)

unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
write_log(f"SUCCESS: reimported {len(CLIPS)} Walter clips.")
