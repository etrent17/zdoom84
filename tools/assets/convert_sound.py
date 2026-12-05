#!/usr/bin/env python3
"""Convert PCM WAV input into an unsigned 8-bit mono C asset."""

import argparse
from pathlib import Path
import re
import struct
import sys
import wave


def c_values(values, width=16):
    return ",\n    ".join(", ".join(str(value) for value in values[i:i + width])
                           for i in range(0, len(values), width))


def read_samples(source):
    with wave.open(str(source), "rb") as wav:
        channels = wav.getnchannels()
        sample_width = wav.getsampwidth()
        rate = wav.getframerate()
        frames = wav.readframes(wav.getnframes())

    if channels not in (1, 2) or sample_width not in (1, 2):
        raise ValueError("WAV must use 8-bit or 16-bit mono or stereo PCM")
    if rate <= 0:
        raise ValueError("WAV sample rate must be positive")

    samples = []
    stride = channels * sample_width
    for offset in range(0, len(frames), stride):
        channel_values = []
        for channel in range(channels):
            start = offset + channel * sample_width
            if sample_width == 1:
                channel_values.append(frames[start] - 128)
            else:
                channel_values.append(struct.unpack_from("<h", frames, start)[0] >> 8)
        samples.append(sum(channel_values) // channels)
    return rate, samples


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--symbol", required=True)
    parser.add_argument("--rate", type=int, default=8192)
    args = parser.parse_args()

    if args.rate < 1000 or args.rate > 22050:
        print("--rate must be in 1000..22050", file=sys.stderr)
        return 1
    try:
        source_rate, samples = read_samples(args.source)
    except (OSError, wave.Error, ValueError) as exc:
        print(f"cannot convert WAV: {exc}", file=sys.stderr)
        return 1

    output_samples = []
    for index in range((len(samples) * args.rate + source_rate - 1) // source_rate):
        source_index = min((index * source_rate) // args.rate, len(samples) - 1)
        output_samples.append(samples[source_index] + 128)

    guard = re.sub(r"[^A-Za-z0-9]", "_", args.symbol).upper() + "_ASSET_H"
    output = f"""/* Generated from {args.source.as_posix()}; do not edit. */
#ifndef {guard}
#define {guard}

#include <stdint.h>

#define {args.symbol}_RATE {args.rate}
#define {args.symbol}_SAMPLE_COUNT {len(output_samples)}

static const uint8_t {args.symbol}_samples[] = {{
    {c_values(output_samples)}
}};

#endif
"""
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(output, encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
