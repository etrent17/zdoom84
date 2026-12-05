# CE bring-up program

This directory contains the first independent TI-84 Plus CE executable for the port.

It intentionally does not include the original zDoom source yet. Its purpose is to establish:

- A working CEdev build
- A valid `.8xp` output
- Graphics initialization and framebuffer access
- Keyboard input
- Clean return to the TI-OS

Once this program builds and runs, the platform layer can be expanded and the original engine can be migrated incrementally.
