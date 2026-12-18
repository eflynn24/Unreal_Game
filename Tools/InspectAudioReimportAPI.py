import os
import unreal

project_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
output_path = os.path.join(project_dir, "Saved", "QwenWalter", "audio_reimport_api.txt")
names = [name for name in dir(unreal) if any(key in name.lower() for key in ("audio", "assettools", "importtask", "soundwave", "reimport"))]
lines = ["Unreal Python audio/import symbols:"]
lines.extend(names)
for class_name in ("AssetTools", "AssetImportTask", "AssetToolsHelpers", "AutomatedAssetImportData", "SoundWave"):
    value = getattr(unreal, class_name, None)
    if value:
        lines.append(f"\n{class_name} members:")
        lines.extend(str(member) for member in dir(value) if any(key in member.lower() for key in ("import", "replace", "source", "reimport", "filename", "save")))
with open(output_path, "w", encoding="utf-8") as output:
    output.write("\n".join(lines))
unreal.log("Wrote audio reimport API inventory: " + output_path)
