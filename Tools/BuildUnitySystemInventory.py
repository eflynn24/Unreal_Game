#!/usr/bin/env python3
"""Inventory Unity C# source symbols and scenes for controlled UE migration.

The symbol references are a conservative text scan, not a compiler dependency graph.
They help locate related partial classes and callers; Unity's Assembly-CSharp compile
and the existing integration checks remain authoritative for runtime behavior.
"""

from __future__ import annotations

import argparse
import csv
import re
from collections import defaultdict
from pathlib import Path


DECLARATION = re.compile(
    r"\b(?:class|struct|enum|interface|record)\s+([A-Za-z_]\w*)"
)
BUILD_SCENE = re.compile(
    r"-\s+enabled:\s*(?P<enabled>[01])\s*\n"
    r"\s+path:\s*(?P<path>[^\r\n]+)\s*\n"
    r"\s+guid:\s*(?P<guid>[0-9a-fA-F]+)",
    re.MULTILINE,
)


def feature_area(relative: Path) -> str:
    path = relative.as_posix()
    name = relative.name
    if "/Assets/Editor/" in f"/{path}/" or path.startswith("Assets/Editor/"):
        return "Editor authoring and validation tooling"
    if "/Diagnostics/" in f"/{path}/":
        return "Character diagnostics"
    if name.startswith("MotelService"):
        return "Hospitality domain, reservations, operations, finance"
    if name.startswith("CountyPortfolio") or name == "PropertyIdentity.cs":
        return "Portfolio, property identity, ownership and finance"
    if name.startswith("RegionalCrime") or ".Crime." in name:
        return "Crime, security and incident state"
    if name.startswith("RegionalWorld") or name.startswith("CityBusiness") or name in {
        "ForestRegion.cs", "ForestLayout.cs", "EvergreenLayout.cs",
        "RiversideHotelLayout.cs", "UpscaleHotelLayout.cs", "PropertyTravelManager.cs",
    }:
        return "Regional world registry, road graph and property layout"
    if name.startswith("MotelWorld") or name in {
        "PineForestEnvironment.cs", "PineForestRenderer.cs", "NativeForestEnvironment.cs",
        "ForestRegion.cs", "ForestLayout.cs", "RoadsideColorGrade.cs",
    }:
        return "World construction, forest and presentation"
    if name.startswith("PropertyView"):
        return "Player-facing management UI and interactions"
    if name in {"MotelWalker.cs", "CharacterPresentationDriver.cs", "CaretakerCorrectives.cs",
                "HumanoidHandPoses.cs", "HumanoidContactGeometry.cs", "PineForestWalkController.cs"}:
        return "Player character, locomotion and presentation"
    if name in {"PlayerCar.cs", "VehicleVisual.cs", "VehicleRecord.cs", "MotelSedanVisual.cs",
                "ParkingPilot.cs", "ValetLot.cs", "ValetWalkRoute.cs"}:
        return "Vehicles, parking and valet"
    if name in {"LanSession.cs", "LanWorldState.cs"} or ".Lan." in name:
        return "LAN networking"
    if name == "StaffRole.cs":
        return "Employee role definitions"
    return "Shared runtime support"


def source_layer(relative: Path) -> str:
    path = relative.as_posix()
    if path.startswith("Assets/Editor/"):
        return "Editor-only authoring/checks"
    if "/Diagnostics/" in f"/{path}/":
        return "Runtime diagnostics"
    return "Runtime"


def read_types(source: Path) -> tuple[str, list[str]]:
    content = source.read_text(encoding="utf-8", errors="replace")
    types = sorted(set(DECLARATION.findall(content)))
    return content, types


def collect_scripts(project: Path, output: Path) -> int:
    source_roots = [project / "Assets" / "Scripts", project / "Assets" / "Editor"]
    files = sorted(
        (file for root in source_roots if root.exists() for file in root.rglob("*.cs")),
        key=lambda file: file.relative_to(project).as_posix().lower(),
    )
    contents: dict[Path, str] = {}
    types_by_file: dict[Path, list[str]] = {}
    owners: dict[str, set[Path]] = defaultdict(set)
    for file in files:
        content, types = read_types(file)
        relative = file.relative_to(project)
        contents[relative] = content
        types_by_file[relative] = types
        for type_name in types:
            owners[type_name].add(relative)

    output.mkdir(parents=True, exist_ok=True)
    fields = [
        "source_file",
        "layer",
        "feature_area",
        "declared_types",
        "symbol_reference_files_static_scan",
        "line_count",
        "source_status",
    ]
    with (output / "UnityScriptInventory.csv").open("w", newline="", encoding="utf-8-sig") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        for relative, content in contents.items():
            references: set[Path] = set()
            for type_name, type_files in owners.items():
                if re.search(rf"\b{re.escape(type_name)}\b", content):
                    references.update(type_files - {relative})
            writer.writerow({
                "source_file": relative.as_posix(),
                "layer": source_layer(relative),
                "feature_area": feature_area(relative),
                "declared_types": ";".join(types_by_file[relative]),
                "symbol_reference_files_static_scan": ";".join(sorted(p.as_posix() for p in references)),
                "line_count": content.count("\n") + (1 if content else 0),
                "source_status": "Unity source present; inspect behavior/tests before UE parity claim",
            })
    return len(files)


def collect_scenes(project: Path, output: Path) -> int:
    settings_path = project / "ProjectSettings" / "EditorBuildSettings.asset"
    settings = settings_path.read_text(encoding="utf-8", errors="replace") if settings_path.exists() else ""
    build_scenes: dict[str, tuple[bool, str, int]] = {}
    build_index = 0
    for record in BUILD_SCENE.finditer(settings):
        enabled = record.group("enabled") == "1"
        path = record.group("path").strip()
        guid = record.group("guid").strip()
        build_scenes[path] = (enabled, guid, build_index if enabled else -1)
        if enabled:
            build_index += 1

    scene_files = sorted((project / "Assets").rglob("*.unity"), key=lambda file: file.as_posix().lower())
    fields = ["scene_path", "unity_guid", "enabled_in_build", "build_index", "serialized_gameobject_count", "runtime_generated_content_note"]
    with (output / "UnitySceneInventory.csv").open("w", newline="", encoding="utf-8-sig") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        for scene in scene_files:
            relative = scene.relative_to(project).as_posix()
            enabled, guid, index = build_scenes.get(relative, (False, "", -1))
            meta = Path(str(scene) + ".meta")
            if not guid and meta.exists():
                match = re.search(r"^guid:\s*([0-9a-fA-F]+)\s*$", meta.read_text(encoding="utf-8", errors="replace"), re.M)
                guid = match.group(1) if match else ""
            text = scene.read_text(encoding="utf-8", errors="replace")
            writer.writerow({
                "scene_path": relative,
                "unity_guid": guid,
                "enabled_in_build": enabled,
                "build_index": index,
                "serialized_gameobject_count": len(re.findall(r"^--- !u!1 &", text, re.M)),
                "runtime_generated_content_note": "Scene YAML omits runtime procedural objects; export/capture MotelWorld, CityBusinessLayout and forest generators separately.",
            })
    return len(scene_files)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("unity_project", type=Path, help="Unity project root containing Assets and ProjectSettings")
    parser.add_argument("output_directory", type=Path, help="Destination directory for migration CSV inventories")
    arguments = parser.parse_args()
    project = arguments.unity_project.resolve()
    output = arguments.output_directory.resolve()
    script_count = collect_scripts(project, output)
    scene_count = collect_scenes(project, output)
    print(f"Indexed {script_count} C# files and {scene_count} scenes under {project} -> {output}")


if __name__ == "__main__":
    main()
