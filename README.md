# zdoom84

This repository is a fork and porting effort based on [gh/zdoom](https://hub.darcs.net/gh/zdoom).

The original project is a small Doom-like engine written in Z80 assembly for the TI-83/83+ family. This fork targets the TI-84 Plus CE and its eZ80 processor.

## Upstream

- Original project: https://hub.darcs.net/gh/zdoom
- Original version reviewed: zDoom 0.12 (2007-06-29)
- Original project attribution: Guillaume Hoffmann, Lance Burns, Alexis Guinamard, and Raphael Siryani

This repository is an independent, unofficial porting effort and is not affiliated with Texas Instruments or id Software.

## Porting goals

- Build for the TI-84 Plus CE/eZ80
- Replace TI-83/83+ system, display, input, and interrupt interfaces
- Preserve the original engine and gameplay where practical
- Evaluate a native CE graphics path while retaining the original low-resolution renderer as a baseline

