# CE bring-up program

This directory contains the first independent TI-84 Plus CE executable for the port.

## Layer ownership

The renderer and CE platform have separate responsibilities:

- renderer/ owns the single 96x64 8-bit logical framebuffer.
- renderer/ owns all logical pixels, spans, rectangles, lines, and scene drawing.
- platform/ owns CE initialization, keyboard input, and display presentation.
- The platform receives a read-only framebuffer pointer and scales it to 320x240.
- The platform does not allocate or modify the logical framebuffer.

## Renderer memory contract

The renderer remains at the fixed 96x64 logical resolution.

- Renderer framebuffer: 96 * 64 = 6,144 bytes.
- No heap allocation.
- No additional frame-sized arrays.
- No 320x240 software backbuffer.
- Presentation uses bounded local variables only.
- A future raycaster depth buffer must remain a 96-byte column array.

The current test scene is drawn into the renderer-owned logical buffer and then presented by the CE platform layer. Arrow keys shift the vanishing point; CLEAR exits.

The build establishes:

- A working CEdev build
- A valid 8xp output
- Graphics initialization and framebuffer access
- Keyboard input
- Clean return to the TI-OS
- Separate renderer and platform layers

## Host-side tests

The renderer is plain C and is tested on the host without the CE toolchain:

```sh
sh tests/run_host_tests.sh              # everything, including ASan + UBSan
sh tests/run_host_tests.sh --no-sanitizers
```

- `tests/test_renderer.c`: focused behaviour tests for each primitive.
- `tests/test_renderer_exhaustive.c`: compile-time 96x64 / 320x240 geometry assertions, every primitive swept past all four edges and compared against an independent reference model, line invariants and clipping equivalence, and scene clamping plus golden checksums. The reference-model buffers live only in the test binary.
- `tests/check_memory.sh`: inspects the compiled renderer object and fails if writable static storage is anything other than the single 6,144-byte `logical_buffer`, if any heap symbol is referenced, or if a 320x240 buffer or platform-owned array appears in `src/`.

If the test scene is changed intentionally, regenerate the golden checksums in `test_renderer_exhaustive.c`.
