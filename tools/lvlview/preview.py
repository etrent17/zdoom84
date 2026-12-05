#!/usr/bin/env python3
"""Render a JSON map as a readable terminal grid."""

import argparse
import json
from pathlib import Path
import sys


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    try:
        data = json.loads(args.source.read_text(encoding="utf-8"))
        rows = [list(row) for row in data["tiles"]]
        markers = {"enemy": "E", "health": "H", "ammo": "A"}
        rows[data["spawn"]["y"]][data["spawn"]["x"]] = "S"
        rows[data["exit"]["y"]][data["exit"]["x"]] = "X"
        for item in data.get("objects", []):
            rows[item["y"]][item["x"]] = markers.get(item["type"], "?")
    except (OSError, KeyError, TypeError, json.JSONDecodeError) as exc:
        print(f"map preview failed: {exc}", file=sys.stderr)
        return 1

    text = f"{data.get('name', args.source.stem)}\n" + "\n".join("".join(row) for row in rows)
    text += "\n\nLegend: # wall, . floor, S spawn, X exit, E enemy, H health, A ammo\n"
    if args.output:
        args.output.write_text(text, encoding="utf-8")
    else:
        print(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
