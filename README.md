# zdoom84

A new TI-84 Plus CE game project inspired by and forked from the historical [gh/zdoom](https://hub.darcs.net/gh/zdoom) project.

The original project is a small Doom-like engine written in Z80 assembly for the TI-83/83+ family. We are preserving its attribution and using it as a design and reference source, but we are not attempting a strict engine port.

This project targets the TI-84 Plus CE and its eZ80 processor using a new CE-native architecture.

## Upstream

- Original project: https://hub.darcs.net/gh/zdoom
- Original version reviewed: zDoom 0.12 (2007-06-29)
- Original project attribution: Guillaume Hoffmann, Lance Burns, Alexis Guinamard, and Raphael Siryani

This repository is an independent, unofficial project and is not affiliated with Texas Instruments or id Software.

## Project direction

The original TI-83/83+ engine is now reference material rather than the runtime foundation. New code will be written for the TI-84 Plus CE and will use the CEdev toolchain.

The new architecture is divided into:

```text
CE platform
    ↓
Input / timing / framebuffer
    ↓
Game loop
    ↓
Logical 96×64 renderer
    ↓
World, enemies, weapons, menus, and persistence
```

This approach lets us preserve the original project's compact low-resolution design while avoiding obsolete ION, TI-83 memory maps, SPASM syntax, and hardware-specific interrupt code.

## Current status

- CEdev build is working.
- `bin/ZDOOM84.8xp` has been successfully tested on a TI-84 Plus CE.
- LibLoad and the CE libraries are required on the calculator.
- The CE platform layer is separated into `src/platform/ce_platform.c` and `src/platform/ce_platform.h`.
- Graphics initialization, framebuffer presentation, keyboard input, timing, and clean shutdown are working.
- A 96×64 logical framebuffer is scaled 3× by default and centered on the 320×240 CE display. The smaller 2× path remains available with `-DZDOOM84_LOGICAL_SCALE=2`; hardware testing showed that 2× is harder to see.
- A debug frame-time overlay is available with `make DEBUG_FRAME_TIME=1`; it shows the previous presented frame's milliseconds and simulation tick count.
- The raycaster uses 64 columns by default for performance; full-detail builds can use `-DZDOOM84_RAYCASTER_COLUMNS=96`, and 48 columns remains available for a lower-detail fallback. Each cast result stretches across its covered display columns.
- Performance note: the 2× presentation and reduced-column modes are intended as CE performance options. The debug overlay is the authoritative frame-time measurement on CEmu or hardware; `tests/benchmark_raycaster.c` provides a repeatable host-side comparison, but host timings are not hardware claims. Record measured CEmu/TI-84 Plus CE values in the PR before selecting a non-default mode.
- The current test program includes a non-blocking frame loop and movable logical test object.
- Pull requests are checked automatically with GitHub Actions.

## Limitations

Audio is not supported. The game provides visual feedback for gameplay events.

## Development workflow

`main` is the stable integration branch.

All new features, fixes, experiments, and refactors must be developed on a separate branch before reaching `main`.

Recommended branch names:

- `feature/<short-name>`
- `fix/<short-name>`
- `docs/<short-name>`
- `refactor/<short-name>`

Workflow:

```sh
git switch main
git pull
git switch -c feature/my-change
# make and test changes
git push -u origin feature/my-change
# open a pull request into main
```

Do not push unfinished feature work directly to `main`. A pull request should build successfully and pass the GitHub Actions checks before it is merged.

## Roadmap

### Phase 1: CE foundation

- Maintain the CEdev build and pull-request validation.
- Keep the working CE platform abstraction.
- Provide keyboard polling, frame timing, framebuffer access, and clean shutdown.
- Keep the 96×64 logical framebuffer as the initial rendering target.

### Phase 2: Renderer core

- Create a standalone renderer module.
- Implement logical pixels, columns, vertical spans, lines, and rectangles.
- Port the original wall-rendering concepts into new CE-native code.
- Add a simple first-person test scene.
- Measure frame time on real hardware.

### Phase 3: World and map system

- Define a compact 2D tile/map format.
- Port the useful level-compression ideas from the original project.
- Add collision and player movement.
- Add a map/debug view for development.

### Phase 4: Raycaster and game loop

- Implement fixed-point player coordinates and angles.
- Implement a column-based raycaster.
- Render wall heights into the 96×64 logical buffer.
- Add deterministic frame timing.
- Add profiling counters and a debug mode.

### Phase 5: Sprites and gameplay objects

- Convert the original sprite-generation workflow where useful.
- Create a CE-friendly sprite format.
- Add billboarded enemies and pickups.
- Add depth ordering and clipping.
- Add weapons and projectiles.

### Phase 6: Gameplay systems

- Add enemy state machines and damage handling.
- Add health, ammunition, weapons, and level transitions.
- Add menus and configuration.
- Add save/load support using CE-compatible storage.

### Phase 7: Content and polish

- Add original maps, sprites, and interface assets.
- Improve color use while preserving the low-resolution design.
- Add optional 320×240 presentation modes if performance allows.
- Tune controls, difficulty, and frame pacing.

### Phase 8: Release

- Test on real TI-84 Plus CE hardware and CEmu.
- Verify clean exit and OS stability.
- Document required LibLoad and CE library versions.
- Produce a reproducible release build.

### Performance roadmap for early CE hardware

The March 2015 revision is the performance worst case: its memory wait states
make runtime work behave much closer to a 6 MHz CPU than a nominal 48 MHz
CPU. The current hardware-informed defaults are 3× presentation and 64
raycaster columns. Keep the 96×64 logical framebuffer and improve the hot
paths in this order:

1. Generate fixed-point lookup tables on the host: trigonometry, reciprocals,
   ray-angle profiles, wall heights, palette shading, and sprite animation
   metadata. The calculator should only perform table lookups and integer math
   during gameplay.
2. Replace raycaster trigonometry and inner-loop divisions with generated
   tables, compact DDA data, and safe 24-bit/32-bit arithmetic.
3. Convert sprites to packed masks or row-run data so transparent pixels and
   palette work are skipped rather than processed one pixel at a time.
4. Add scene-dirty tracking and dirty logical rows/rectangles so unchanged
   content is not scaled into VRAM again.
5. Keep simulation deterministic while budgeting work: sample input every
   loop, consider a 30 Hz simulation option, stagger enemy AI and line-of-sight
   checks, and degrade optional visual effects before simulation.
6. Measure subsystem times separately: simulation, raycasting, sprites,
   scaling, and presentation. Use the debug overlay and record CEmu and
   hardware results in the performance notes.
7. Only after those changes, evaluate a custom packed 1-bit/2-bit/4-bit
   presentation path. It requires custom LCD/VRAM routines and should not
   replace the readable 3× color default without hardware measurements.

## Original source disposition

The original source remains useful as reference material:

- `rays.z80`: raycasting concepts and lookup-table ideas
- `display.z80`: wall and sprite rendering concepts
- `ai.z80`: enemy behavior ideas
- `lvl.z80` and `newlvl.z80`: map and level-loading concepts
- `menu.z80`: menu behavior and layout ideas
- `compress.py` and `sprites.py`: asset-pipeline starting points

The following are not part of the new runtime architecture:

- `system.inc`
- `intrrpt.z80`
- `doom.z80`
- Old ION/TI-83 memory definitions
- The legacy SPASM build script

Original Doom artwork or other third-party assets may have separate rights from the source code. New or replacement assets should be original or appropriately licensed.
