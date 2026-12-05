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
