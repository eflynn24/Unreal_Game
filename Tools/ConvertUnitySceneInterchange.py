#!/usr/bin/env python3
"""Convert Unity scene-export JSON vectors/quaternions to UE centimeter space."""

from __future__ import annotations

import argparse
import json
import math
from pathlib import Path
from typing import Iterable


def vec3(value: dict) -> tuple[float, float, float]:
    return float(value.get("x", 0)), float(value.get("y", 0)), float(value.get("z", 0))


def vec2(value: dict) -> tuple[float, float]:
    return float(value.get("x", 0)), float(value.get("y", 0))


def to_ue_position(unity: dict) -> dict:
    x, y, z = vec3(unity)
    return {"x": z * 100.0, "y": x * 100.0, "z": y * 100.0}


def to_ue_scale(unity: dict) -> dict:
    x, y, z = vec3(unity)
    return {"x": z, "y": x, "z": y}


def qmul(a: tuple[float, float, float, float], b: tuple[float, float, float, float]) -> tuple[float, float, float, float]:
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (
        aw * bx + ax * bw + ay * bz - az * by,
        aw * by - ax * bz + ay * bw + az * bx,
        aw * bz + ax * by - ay * bx + az * bw,
        aw * bw - ax * bx - ay * by - az * bz,
    )


def to_ue_rotation(unity: dict) -> dict:
    q = tuple(float(unity.get(k, default)) for k, default in (("x", 0), ("y", 0), ("z", 0), ("w", 1)))
    # The basis rotation maps Unity +X -> UE +Y, Unity +Y -> UE +Z,
    # and Unity +Z -> UE +X. Conjugating retains orientation in the new basis.
    basis = (0.5, 0.5, 0.5, 0.5)
    inverse_basis = (-basis[0], -basis[1], -basis[2], basis[3])
    converted = qmul(qmul(basis, q), inverse_basis)
    magnitude = math.sqrt(sum(component * component for component in converted))
    if magnitude > 1e-12:
        converted = tuple(component / magnitude for component in converted)
    return dict(zip(("x", "y", "z", "w"), converted))


def to_ue_region_bounds(minimum: dict, maximum: dict) -> dict:
    min_x, min_z = vec2(minimum)
    max_x, max_z = vec2(maximum)
    return {
        "minXYCm": {"x": min_z * 100.0, "y": min_x * 100.0},
        "maxXYCm": {"x": max_z * 100.0, "y": max_x * 100.0},
    }


def converted_point_records(points: Iterable[dict]) -> list[dict]:
    return [to_ue_position(point) for point in points]


def convert(source: dict) -> dict:
    output = {
        "format": "evergreen-unreal-scene-interchange-v1",
        "sourceFormat": source.get("format"),
        "unityVersion": source.get("unityVersion"),
        "coordinateSystem": {
            "worldUnit": "centimeter",
            "worldAxes": "+X forward/north, +Y right/east, +Z up",
            "sourceToTarget": "UE=(Unity.z,Unity.x,Unity.y)*100",
            "rotationRule": "qUE = qBasis * qUnity * inverse(qBasis), where qBasis=(0.5,0.5,0.5,0.5)",
        },
        "licenseNote": source.get("licenseNote", ""),
        "worldRegistryExportError": source.get("worldRegistryExportError", ""),
        "scenes": [],
        "worldLocations": [],
        "roadRoutes": [],
        "districts": [],
    }
    for scene in source.get("scenes", []):
        scene_out = {
            "scenePath": scene.get("scenePath", ""),
            "enabledInBuild": bool(scene.get("enabledInBuild", False)),
            "actors": [],
        }
        for actor in scene.get("actors", []):
            converted = dict(actor)
            converted["unrealWorldPositionCm"] = to_ue_position(actor.get("worldPositionMeters", {}))
            converted["unrealWorldRotation"] = to_ue_rotation(actor.get("worldRotation", {}))
            converted["unrealWorldScale"] = to_ue_scale(actor.get("worldScale", {}))
            converted["unrealLocalPositionCm"] = to_ue_position(actor.get("localPositionMeters", {}))
            converted["unrealLocalRotation"] = to_ue_rotation(actor.get("localRotation", {}))
            converted["unrealLocalScale"] = to_ue_scale(actor.get("localScale", {}))
            terrain = actor.get("terrainData")
            if isinstance(terrain, dict) and terrain.get("terrainSizeMeters"):
                terrain["terrainSizeCentimeters"] = to_ue_position(terrain["terrainSizeMeters"])
            scene_out["actors"].append(converted)
        output["scenes"].append(scene_out)

    for location in source.get("worldLocations", []):
        converted = dict(location)
        for source_field, target_field in (
            ("positionMeters", "unrealPositionCm"),
            ("accessPointMeters", "unrealAccessPointCm"),
            ("entrancePointMeters", "unrealEntrancePointCm"),
            ("parkingPointMeters", "unrealParkingPointCm"),
        ):
            converted[target_field] = to_ue_position(location.get(source_field, {}))
        ux, uy = vec2(location.get("footprintMeters", {}))
        converted["footprintCm"] = {"x": uy * 100.0, "y": ux * 100.0}
        output["worldLocations"].append(converted)

    output["roadRoutes"] = [
        {"pointsCm": converted_point_records(route.get("pointsMeters", []))}
        for route in source.get("roadRoutes", [])
    ]
    for district in source.get("districts", []):
        converted = dict(district)
        converted.update(to_ue_region_bounds(district.get("minimumMeters", {}), district.get("maximumMeters", {})))
        output["districts"].append(converted)
    return output


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("input_json", type=Path)
    parser.add_argument("output_json", type=Path)
    args = parser.parse_args()
    source = json.loads(args.input_json.read_text(encoding="utf-8"))
    converted = convert(source)
    args.output_json.parent.mkdir(parents=True, exist_ok=True)
    args.output_json.write_text(json.dumps(converted, indent=2), encoding="utf-8")
    print(f"Converted {len(converted['scenes'])} scenes, {len(converted['worldLocations'])} world locations and {len(converted['roadRoutes'])} road routes.")


if __name__ == "__main__":
    main()
