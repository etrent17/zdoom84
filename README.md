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

## Current status

- CEdev build is working.
- `bin/ZDOOM84.8xp` has been successfully tested on a TI-84 Plus CE.
- The CE platform layer is separated into `src/platform/ce_platform.c` and `src/platform/ce_platform.h`.
- Graphics initialization, framebuffer presentation, keyboard input, and clean shutdown are working.
- The bring-up now includes a non-blocking input poll, a 16 ms frame delay, and a movable test object.

## Porting timeline

### 1. Establish the CE toolchain

- Choose native CE assembly or a C/assembly hybrid.
- Replace the old SPASM build with a reproducible CE build.
- Produce a minimal runnable CE program.

### 2. Create a platform abstraction

Replace the TI-83/83+ system layer with CE-specific modules for:

- Program entry and exit
- Memory allocation
- Keyboard input
- Framebuffer access
- Timing
- Interrupts
- Save storage

### 3. Boot test

Before porting the game, display a test screen and verify:

- The program starts and exits cleanly.
- Keyboard input works.
- Screen-buffer writes work.
- Timing is stable.
- The calculator does not reset or corrupt the operating system.

### 4. Port the renderer

- First render the existing 96×64 monochrome image.
- Connect the existing wall, sprite, weapon, and HUD routines.
- Consider scaling or 320×240 color output only after the baseline renderer works.

### 5. Port the game loop

- Replace the old interrupt-driven timing model.
- Initially use a controlled main loop with a frame counter.
- Reintroduce interrupts only if they provide a clear benefit.

### 6. Port menus and persistence

- Adapt menu coordinates and text rendering.
- Implement CE-compatible save behavior.
- Verify suspend, continue, game-over, and level transitions.

### 7. Optimize and enhance

- Profile ray casting and sprite drawing.
- Increase resolution or color depth.
- Add CE-specific controls and optional visual effects.

## CE bring-up project

The `makefile` and `src/` directory contain an independent first executable for the TI-84 Plus CE. This bring-up program is intentionally separate from the original engine and is used to verify the CEdev build, graphics initialization, framebuffer access, keyboard input, timing, and clean return to the TI-OS.

Build it with the current CEdev toolchain:

```sh
make
```

The resulting program should be placed in `bin/ZDOOM84.8xp`.

Once this baseline builds and runs, the CE platform layer can be expanded and the original engine can be migrated incrementally.

## File triage

The first original-engine files requiring substantial changes are:

1. `build`
2. `system.inc`
3. `doom.z80`
4. `intrrpt.z80`
5. Hardware-dependent portions of `routines.z80`
6. `display.z80`

The game logic should remain largely intact until the CE platform layer and a basic framebuffer are working.
