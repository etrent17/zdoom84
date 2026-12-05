# Phase 7 assets

This directory contains the project-owned content used by the CE-native runtime. It is intentionally separate from the historical Z80 reference files at the repository root.

## Directory layout

- `maps/` — authored level source files and generated map data.
- `sprites/` — original source art, conversion inputs, and generated sprite data.
- `interface/` — title, HUD, menu, status, and transition graphics.
- `sounds/` — original or appropriately licensed sound-effect source and generated runtime data.

## Ownership and licensing

Only original content created for this project or content distributed under a compatible license may be added here. Do not add Doom, id Software, Texas Instruments, or other third-party artwork, audio, maps, fonts, or data unless its license is documented in the asset's adjacent attribution file and permits redistribution in this repository.

Every imported asset must include its source, license, author or origin, and conversion command in an adjacent `README.md` or metadata file. Generated runtime data must identify the source asset it was derived from.

## Source and runtime formats

Keep editable sources with their generated runtime output:

- Maps: human-editable source plus generated C/header data or compiler input.
- Images: lossless source art plus generated CE-friendly indexed sprite/interface data.
- Audio: editable source plus generated playback data matching the platform audio API.

Do not hand-edit generated files. The asset tools under `tools/assets/` are the source of truth for conversions.

## Constraints

All assets must fit the TI-84 Plus CE memory and frame-time budgets. Designs should remain readable at the default 96×64 logical resolution, use the documented project palette, and avoid runtime allocations.
