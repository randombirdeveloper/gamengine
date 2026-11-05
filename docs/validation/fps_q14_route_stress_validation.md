# FPS Q14 Route and Stress Runner with Observable Counters Report

Date: 2026-11-04
Target Findings: D16 (Stress Runner Replicability), D19 (Route Selection & Real Telemetry Counters)
Status: PASSED

## 1. CLI Route Selection & Validation

Implemented native CLI `--route <name>` support in `src/core/engine_run_options.c`:
- Supported route identifiers:
  - `full_level`: Traverses hospital level waypoints, rooms, and door transitions.
  - `heavy_combat`: Drives continuous weapon firing, burst spread compensation, reload cycles, and slot switching.
  - `full_interactions`: Exercises door opening, refrigerator opening/closing, and gurney lie/rise interactions.
  - `spawn_rotation`: Standard circular rotation baseline.
- Invalid route strings immediately fail validation and return `ENGINE_RESULT_ERR_INVALID_ARGUMENT`.

## 2. Route Action Runner

In `src/core/engine_app.c`:
- Replaced monolithic right-turn key injection with `apply_benchmark_route_inputs`.
- During benchmark execution, `apply_benchmark_route_inputs` drives real keyboard/action sequences tailored to the selected route.
- Simulation fixed steps consume action events deterministically.

## 3. Observable Frame Telemetry Counters

Extended `FrameTelemetrySample` in `src/debug/frame_telemetry.h`:
- CSV columns:
  `frame,interval_ms,work_ms,sim_ms,anim_ms,vfx_ms,ui_ms,draw_calls,upload_bytes,alloc_bytes`
- Metrics recorded per frame:
  - `interval_ms`: Wall clock frame delta in milliseconds.
  - `work_ms`: CPU processing time including presentation wait.
  - `sim_ms`: Physics, collision, and game logic update duration.
  - `anim_ms`: Skeletal sampling, IK blending, and matrix palette computation duration.
  - `vfx_ms`: Particle, tracer ribbon, and muzzle flash batch update duration.
  - `ui_ms`: HUD shaping, retained widget layout reconcile, and batch composition duration.
  - `draw_calls`: Actual GPU draw call count.
  - `upload_bytes`: Dynamic vertex/uniform GPU upload volume.
  - `alloc_bytes`: Real-time heap memory allocation watermark (0 in steady-state loop).

## 4. Performance Measure Script Integration

Updated `scripts/measure_performance.ps1`:
- Passes `--route $Route` directly to `engine_app.exe`.
- Ingests `draw_calls` and `alloc_bytes` directly from real telemetry CSV rows rather than hardcoded constants.
- Validates measured frames, p50/p95/p99 percentiles, and zero frames exceeding 50ms.

