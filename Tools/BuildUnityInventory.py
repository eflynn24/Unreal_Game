#!/usr/bin/env python3
"""Create a machine-readable Unity asset inventory for the UE migration."""

from __future__ import annotations

import argparse
import csv
import re
from pathlib import Path


def classify(path: Path) -> str:
    suffix = path.suffix.lower()
    p = path.as_posix().lower()
    if suffix == ".cs": return "Unity code"
    if suffix == ".unity": return "Unity scene"
    if suffix == ".prefab": return "Unity prefab"
    if suffix in {".fbx", ".glb", ".gltf", ".obj", ".blend"}: return "Geometry or rig"
    if suffix in {".mat", ".shader", ".cginc"}: return "Material or shader"
    if suffix in {".png", ".jpg", ".jpeg", ".tga", ".hdr", ".exr"}: return "Image or texture"
    if suffix in {".wav", ".mp3", ".ogg"}: return "Audio"
    if suffix in {".anim", ".controller"}: return "Animation"
    if suffix in {".json", ".asset", ".terrainlayer"}: return "Data or terrain"
    if suffix in {".ttf", ".otf"}: return "Font"
    if "reference" in p or "/art/" in p: return "Reference image or art"
    return "Other"


def license_note(path: Path) -> str:
    p = path.as_posix().lower()
    if "/characters/gait/" in p:
        return "CMU MoCap; commercial use permitted, direct resale of data/derivatives prohibited; preserve attribution"
    if "/characters/caretakerfield/" in p or "/characters/guest-" in p or "/characters/bellhop/" in p or "/characters/receptionist/" in p:
        return "MakeHuman CC0/Ara 3D Gen provenance documented; verify each derivative and preserve credits"
    if "/resources/lobby/" in p:
        return "See Assets/Resources/Lobby/Attribution.txt; includes CC0 and CC BY 4.0 material"
    if "/guestrooms/" in p:
        return "See GUEST_ROOM_ASSETS.md; source mix includes CC BY 4.0, CC0 and original project models"
    if "/exterior/" in p or "/forestmotel/" in p or "/forest/" in p:
        return "See EXTERIOR_ASSETS.md and PINE_HAVEN_ASSETS.md; asset-specific credit/terms apply"
    if "/fonts/" in p:
        return "Review adjacent license file before transfer"
    if path.suffix.lower() in {".cs", ".unity", ".prefab", ".mat", ".asset", ".controller", ".anim"}:
        return "Original project content; preserve project copyright and check embedded dependencies"
    return "Not individually verified; keep out of UE distribution until source and license are checked"


def transfer_action(path: Path) -> str:
    suffix = path.suffix.lower()
    if suffix in {".fbx", ".glb", ".gltf", ".obj"}:
        return "Import after source/license and scale/orientation review"
    if suffix in {".png", ".jpg", ".jpeg", ".tga", ".hdr", ".exr", ".wav", ".ttf", ".otf"}:
        return "Direct import subject to license and color/audio/font settings review"
    if suffix == ".unity": return "Reconstruct using exported hierarchy/transforms; Unity scene file is not portable"
    if suffix == ".prefab": return "Rebuild as UE Blueprint/actor from referenced source assets"
    if suffix == ".mat" or suffix in {".shader", ".cginc"}: return "Recreate UE material/shader graph; reuse source texture maps"
    if suffix == ".cs": return "Port behavior to C++/Blueprint; do not copy Unity runtime code verbatim"
    if suffix in {".asset", ".json", ".terrainlayer", ".anim", ".controller"}:
        return "Schema-specific conversion or reauthoring required"
    return "Review for reference-only, build-only or unsupported content"


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("unity_project", type=Path, help="Path to the Unity project root")
    parser.add_argument("output_csv", type=Path, help="Destination CSV path")
    args = parser.parse_args()
    root = args.unity_project.resolve()
    assets = root / "Assets"
    args.output_csv.parent.mkdir(parents=True, exist_ok=True)
    with args.output_csv.open("w", newline="", encoding="utf-8-sig") as f:
        writer = csv.DictWriter(f, fieldnames=["unity_guid", "relative_path", "category", "extension", "bytes", "license_review", "transfer_action", "migration_status"], lineterminator="\n")
        writer.writeheader()
        for path in sorted(p for p in assets.rglob("*") if p.is_file() and p.suffix != ".meta"):
            relative = path.relative_to(root)
            meta = Path(str(path) + ".meta")
            guid_match = re.search(r"^guid:\s*([0-9a-fA-F]+)\s*$", meta.read_text(errors="replace"), re.M) if meta.exists() else None
            writer.writerow({
                "unity_guid": guid_match.group(1) if guid_match else "",
                "relative_path": relative.as_posix(),
                "category": classify(path),
                "extension": path.suffix.lower(),
                "bytes": path.stat().st_size,
                "license_review": license_note(relative),
                "transfer_action": transfer_action(relative),
                "migration_status": "Inventoried - not yet transferred",
            })
    print(f"Wrote inventory for Unity Assets to {args.output_csv}")


if __name__ == "__main__":
    main()
