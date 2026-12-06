# Performance pass 1

This branch keeps the 96x64 logical renderer and adds optional presentation and
raycaster reductions:

- 3x logical scaling is the default; the smaller 2x mode is available with
  `-DZDOOM84_LOGICAL_SCALE=2`.
- Raycaster detail defaults to 64 columns for performance; 96 or 48 columns
  can be selected with `-DZDOOM84_RAYCASTER_COLUMNS=96` or `48`.
- `make DEBUG_FRAME_TIME=1` overlays the previous presented frame's elapsed
  milliseconds and simulation tick count.

## Host reference measurement

Command: `tests/benchmark_raycaster.c`, compiled with `-O2`, 20,000 renders,
no sprites. Results from the development environment:

| Raycaster columns | Average raycaster render |
| ---: | ---: |
| 96 | 3.521 µs |
| 64 | 2.467 µs |
| 48 | 1.961 µs |

Relative to 96 columns, the 64-column build reduced this isolated host
raycaster cost by approximately 30%, and the 48-column build by approximately
44%. These are host-only reference measurements, not TI-84 Plus CE frame-time
claims.

## Hardware observation

The first hardware test found that the 2x presentation was visibly smaller
than the previous 3x presentation and was harder to read. The default has
therefore been restored to 3x. The same test still showed low frame rates at
the previous 96-column default, so 64 columns is now the default compromise;
96 columns remains available for comparison and 48 columns remains available
as an additional fallback.

## Feel and release measurement

The control constants are centralized in `src/gameplay/session.h`:

- Turn step: 2048 → 4096 fixed-angle units per simulation tick (2x).
- Move step: 8192 → 8448 fixed-position units per tick (3.125%).

Before merging a performance-mode PR, run the debug build in CEmu and on real
TI-84 Plus CE hardware. Record the displayed milliseconds, simulation tick
count, selected scale, selected raycaster columns, and subjective control feel
in the PR. The current hardware-informed defaults are 3x presentation and 64
raycaster columns.

## Next optimization roadmap

The next performance work should remain calculator-local at runtime while
moving expensive preparation to host-side tools:

1. Generate fixed-point trigonometry, reciprocal, ray-profile, wall-height,
   palette-shading, and sprite-animation tables on the host.
2. Use those tables to remove raycaster trigonometry and inner-loop division.
3. Pack sprites as transparency masks or row runs with precomputed palette
   variants.
4. Track dirty scenes, rows, or rectangles to avoid redundant logical-to-VRAM
   presentation work.
5. Preserve deterministic input and simulation while staggering enemy AI and
   line-of-sight work; evaluate a 30 Hz simulation option if measurements
   support it.
6. Add separate timing for simulation, raycasting, sprites, scaling, and
   presentation before selecting further defaults.
7. Treat custom 1-bit/2-bit/4-bit LCD presentation as a later experiment,
   after the 8-bit path has been profiled and optimized.
