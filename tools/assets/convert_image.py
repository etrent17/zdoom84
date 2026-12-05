#!/usr/bin/env python3
"""Convert an ASCII PPM (P3) image into a compact indexed C asset."""

import argparse
from pathlib import Path
import re
import sys


def tokens(path):
    text = re.sub(r"#.*", "", path.read_text(encoding="ascii"))
    return text.split()


def rgb565(red, green, blue):
    return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3)


def c_values(values, width=12):
    return ",\n    ".join(", ".join(str(value) for value in values[i:i + width])
                           for i in range(0, len(values), width))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--symbol", required=True)
    parser.add_argument("--transparent", metavar="RRGGBB",
                        help="Reserve palette index zero for this RGB key")
    args = parser.parse_args()

    values = tokens(args.source)
    if len(values) < 4 or values[0] != "P3":
        print("only ASCII PPM (P3) input is supported", file=sys.stderr)
        return 1

    try:
        width, height, maximum = map(int, values[1:4])
        pixels = list(map(int, values[4:]))
    except ValueError:
        print("PPM header and pixel values must be integers", file=sys.stderr)
        return 1

    if not 1 <= width <= 320 or not 1 <= height <= 240 or maximum != 255:
        print("image must be 1..320 by 1..240 with a 255 color range", file=sys.stderr)
        return 1
    if len(pixels) != width * height * 3 or any(not 0 <= value <= 255 for value in pixels):
        print("PPM pixel count or color range is invalid", file=sys.stderr)
        return 1

    transparent = None
    if args.transparent:
        if not re.fullmatch(r"[0-9a-fA-F]{6}", args.transparent):
            print("--transparent must be RRGGBB", file=sys.stderr)
            return 1
        transparent = tuple(int(args.transparent[i:i + 2], 16) for i in (0, 2, 4))

    palette = []
    indices = []
    for offset in range(0, len(pixels), 3):
        color = tuple(pixels[offset:offset + 3])
        if color == transparent:
            if not palette:
                palette.append(color)
            indices.append(0)
            continue
        if color not in palette:
            palette.append(color)
        indices.append(palette.index(color))

    if len(palette) > 256:
        print("image uses more than 256 colors", file=sys.stderr)
        return 1

    guard = re.sub(r"[^A-Za-z0-9]", "_", args.symbol).upper() + "_ASSET_H"
    palette_values = [rgb565(*color) for color in palette]
    output = f"""/* Generated from {args.source.as_posix()}; do not edit. */
#ifndef {guard}
#define {guard}

#include <stdint.h>

#define {args.symbol}_WIDTH {width}
#define {args.symbol}_HEIGHT {height}
#define {args.symbol}_PALETTE_SIZE {len(palette_values)}

static const uint16_t {args.symbol}_palette[] = {{
    {c_values(palette_values)}
}};

static const uint8_t {args.symbol}_pixels[] = {{
    {c_values(indices)}
}};

#endif
"""
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(output, encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
