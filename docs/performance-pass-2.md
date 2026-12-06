# Performance pass 2: RAM ray math

This branch experiments with the TI-84 Plus CE memory hierarchy while keeping
the 96x64 logical renderer unchanged.

## Changes

- Per-column camera-relative ray directions are built once and retained in RAM.
- The cached player forward vector is reused by the renderer whenever its basis
  is valid, including object projection.
- DDA setup divisions use a 1,024-entry Q16 reciprocal table in RAM. Very small
  denominators fall back to exact division because their reciprocal error would
  otherwise be disproportionately large.
- A `basis_valid` flag protects callers that edit the angle directly, including
  attract mode and older test/integration call sites.
- The memory check reports the additional writable raycaster storage explicitly.

## RAM cost

The current 64-column build adds 4,929 bytes of writable static storage:

| Data | Bytes |
| --- | ---: |
| Column depth buffer | 192 |
| Camera-relative X/Y rays | 512 |
| Column display ranges | 128 |
| Reciprocal table | 4,096 |
| Initialization flag | 1 |

The reciprocal table is generated once during startup. A later refinement can
replace that startup generation with a host-generated initialized data table if
startup time becomes measurable.

## Validation

The complete host functional suite passes with `tests/run_host_tests.sh
--no-sanitizers`, including sprite occlusion, raycaster, campaign, gameplay,
and exhaustive framebuffer tests. The memory check reports:

```text
renderer memory contract holds: 6144 bytes writable static (logical_buffer), no heap
raycaster RAM contract holds: 4929 bytes (column depth, rays, display ranges, reciprocals)
```

The host benchmark is not a CE performance claim. On the development host,
20,000 64-column renders measured approximately 2.46 microseconds with the
reciprocal path and 2.25 microseconds with exact division. This is expected to
be host-dependent: desktop CPUs have fast hardware division, while the CE
optimization targets flash wait states and slow division.

The `ZDOOM84_RAYCASTER_EXACT_MATH` build define retains the old exact DDA
division path for comparison and debugging.

## Hardware measurement required

Build with the CE toolchain and compare the debug frame-time overlay using:

```text
make DEBUG_FRAME_TIME=1
```

Record total presented frame time, simulation ticks, and subjective control
feel on both CEmu and the oldest available TI-84 Plus CE. The 2x presentation
mode and 48-column mode remain independent fallback options if display copying
or fill rate is still dominant.
