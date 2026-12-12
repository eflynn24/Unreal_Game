#!/usr/bin/env python3
"""Create a disposable Unity project copy and add the migration Editor exporter.

The original Unity repository is never edited. Library/build output and Git metadata are
excluded; project assets, Packages, ProjectSettings, scene data, and current worktree files
are copied into a new, non-existing destination.
"""

from __future__ import annotations

import argparse
import shutil
from datetime import datetime
from pathlib import Path


IGNORED = {
    ".git", ".vs", ".idea", "Library", "Temp", "Obj", "Logs",
    "Build", "Builds", "LocalBuilds", "UserSettings",
}


def ignore(directory: str, entries: list[str]) -> set[str]:
    return {entry for entry in entries if entry in IGNORED}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("unity_project", type=Path)
    parser.add_argument("--destination-parent", type=Path, required=True,
                        help="Use an NTFS path mounted in WSL, for example /mnt/c/Users/<you>/UnrealBuild")
    parser.add_argument("--exporter", type=Path,
                        default=Path(__file__).parent / "UnitySceneExporter" / "UnrealMigrationExporter.cs")
    args = parser.parse_args()
    source = args.unity_project.resolve()
    parent = args.destination_parent.resolve()
    if not (source / "Assets").is_dir() or not (source / "ProjectSettings").is_dir():
        raise SystemExit("unity_project must contain Assets/ and ProjectSettings/.")
    if not args.exporter.is_file():
        raise SystemExit("Migration exporter source file not found: " + str(args.exporter))
    parent.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now().strftime("%Y%m%d_%H%M%S")
    destination = parent / ("UnityExportCopy_" + stamp)
    if destination.exists():
        raise SystemExit("Refusing to overwrite existing path: " + str(destination))
    shutil.copytree(source, destination, ignore=ignore, symlinks=True)
    editor_dir = destination / "Assets" / "Editor"
    editor_dir.mkdir(parents=True, exist_ok=True)
    exporter_target = editor_dir / "EvergreenUnrealMigrationExporter.cs"
    shutil.copy2(args.exporter, exporter_target)
    print(destination)
    print("Open only this disposable copy in Unity Hub, then export from the Evergreen Migration menu.")
    print("Unity Editor will create its Library/ and exporter .meta in this copy; the source project is untouched.")


if __name__ == "__main__":
    main()
