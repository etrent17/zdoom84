# CE bring-up program

This directory contains the first independent TI-84 Plus CE executable for the port.

## Renderer memory contract

The renderer remains at the fixed 96x64 logical resolution.

- The platform owns one 8-bit logical framebuffer: 96 * 64 = 6,144 bytes.
- The CE display is only a presentation target; no 320x240 software backbuffer is allocated.
- The renderer allocates no heap memory and owns no additional frame-sized arrays.
- Renderer primitives use bounded local integer variables.
- A raycaster depth buffer, when added later, must remain a 96-byte column array.

The current renderer branch adds clipped pixels, horizontal and vertical spans, rectangles, Bresenham lines, and a perspective test scene. It deliberately does not add map storage, textures, sprites, or raycaster tables yet.

The test scene is drawn into the logical buffer and then scaled 3x by the CE platform layer. Arrow keys shift the vanishing point; CLEAR exits.

The build establishes:

- A working CEdev build
- A valid 8xp output
- Graphics initialization and framebuffer access
- Keyboard input
- Clean return to the TI-OS
- A standalone logical-resolution renderer
