# Performance pass 1

This branch keeps the 96x64 logical renderer and adds optional presentation and
raycaster reductions:

- 2x logical scaling is the default; 3x remains available with
  `-DZDOOM84_LOGICAL_SCALE=3`.
- Raycaster detail defaults to 96 columns; 64 or 48 columns can be selected
  with `-DZDOOM84_RAYCASTER_COLUMNS=64` or `48`.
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

## Feel and release measurement

The control constants are centralized in `src/gameplay/session.h`:

- Turn step: 2048 → 4096 fixed-angle units per simulation tick (2x).
- Move step: 8192 → 8448 fixed-position units per tick (3.125%).

Before merging a performance-mode PR, run the debug build in CEmu and on real
TI-84 Plus CE hardware. Record the displayed milliseconds, simulation tick
count, selected scale, selected raycaster columns, and subjective control feel
in the PR. Keep 96 columns and 2x presentation as the safe default unless the
device measurements justify changing them.
