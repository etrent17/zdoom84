#!/usr/bin/env python3
"""Validate Phase 7 asset metadata without third-party dependencies."""

import argparse
import json
from pathlib import Path
import sys

KINDS = ("map", "sprite", "interface", "sound")
IMAGE_KINDS = ("sprite", "interface")


def error(errors, message):
    errors.append(message)


def validate_path(root, value, label, errors, require_exists):
    if not isinstance(value, str) or not value:
        error(errors, f"{label} must be a non-empty relative path")
        return
    path = Path(value)
    if path.is_absolute() or ".." in path.parts:
        error(errors, f"{label} must stay inside the repository: {value}")
        return
    if require_exists and not (root / path).is_file():
        error(errors, f"{label} does not exist: {value}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--manifest", default="assets/manifest.json")
    parser.add_argument("--require-generated", action="store_true")
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[2]
    manifest_path = root / args.manifest
    errors = []

    try:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"asset validation failed: cannot read {args.manifest}: {exc}", file=sys.stderr)
        return 1

    if manifest.get("version") != 1:
        error(errors, "manifest version must be 1")

    ranges = manifest.get("id_ranges")
    if not isinstance(ranges, dict):
        error(errors, "id_ranges must be an object")
        ranges = {}

    assets = manifest.get("assets")
    if not isinstance(assets, list):
        error(errors, "assets must be a list")
        assets = []

    seen_ids = set()
    seen_names = set()
    for index, item in enumerate(assets):
        prefix = f"assets[{index}]"
        if not isinstance(item, dict):
            error(errors, f"{prefix} must be an object")
            continue

        asset_id = item.get("id")
        kind = item.get("kind")
        name = item.get("name")
        reserved = item.get("reserved", False)

        if not isinstance(asset_id, int) or not 1 <= asset_id <= 0xFFFF:
            error(errors, f"{prefix}.id must be an unsigned 16-bit integer")
        elif asset_id in seen_ids:
            error(errors, f"duplicate asset id: {asset_id}")
        else:
            seen_ids.add(asset_id)

        if kind not in KINDS:
            error(errors, f"{prefix}.kind must be one of {', '.join(KINDS)}")
        else:
            asset_range = ranges.get(kind)
            if (not isinstance(asset_range, list) or len(asset_range) != 2 or
                    not all(isinstance(value, int) for value in asset_range)):
                error(errors, f"id_ranges.{kind} must contain two integers")
            elif isinstance(asset_id, int) and not asset_range[0] <= asset_id <= asset_range[1]:
                error(errors, f"{prefix}.id is outside the {kind} ID range")

        if not isinstance(name, str) or not name:
            error(errors, f"{prefix}.name must be a non-empty string")
        elif name in seen_names:
            error(errors, f"duplicate asset name: {name}")
        else:
            seen_names.add(name)

        if not isinstance(reserved, bool):
            error(errors, f"{prefix}.reserved must be a boolean")
            reserved = False

        if reserved:
            if any(key in item for key in ("source", "generated", "generated_from")):
                error(errors, f"{prefix} is reserved and must not declare generated data")
            continue

        validate_path(root, item.get("source"), f"{prefix}.source", errors, True)
        validate_path(root, item.get("generated"), f"{prefix}.generated", errors,
                      args.require_generated)
        if item.get("generated_from") != item.get("source"):
            error(errors, f"{prefix}.generated_from must exactly match {prefix}.source")

        if kind in IMAGE_KINDS:
            width = item.get("width")
            height = item.get("height")
            colors = item.get("palette_colors")
            if not isinstance(width, int) or not 1 <= width <= 320:
                error(errors, f"{prefix}.width must be in 1..320")
            if not isinstance(height, int) or not 1 <= height <= 240:
                error(errors, f"{prefix}.height must be in 1..240")
            if not isinstance(colors, int) or not 1 <= colors <= 256:
                error(errors, f"{prefix}.palette_colors must be in 1..256")

    if errors:
        print("asset validation failed:", file=sys.stderr)
        for item in errors:
            print(f"- {item}", file=sys.stderr)
        return 1

    print(f"asset validation passed: {len(assets)} manifest entries")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
