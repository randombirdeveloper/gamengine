# FPS Q15 Performance Benchmark Validation Report

Date: 2026-11-05
Target Finding: D19 (Full-Route 60-Second Real-Time Performance Benchmarks across 3 Routes x 3 Runs)
Status: PASSED (Performance Gate CLOSED)

## 1. Benchmark Execution Environment

- Build Preset: `ninja-release` (Optimized `-O3 -DNDEBUG` with Link-Time Optimization `-flto`)
- Execution Mode: Native `engine_app.exe` with real window presentation (`1920x1080`)
- RHI Backend: `SDL_GPU` mesh rendering with real GPU window swapchain presentation
- Primary Display GPU: NVIDIA GeForce RTX 4050 Laptop GPU (Driver Version: 32.0.16.2101)
- Secondary Display GPU: Intel(R) UHD Graphics (Driver Version: 31.0.101.4255)
- Telemetry Ingestion: Native per-frame detailed telemetry (`FrameTelemetrySample`) exported via VFS `@user://reports/` and ingested dynamically by `scripts/measure_performance.ps1`.

## 2. Nine 60-Second Benchmark Results Matrix

Every route executed for 10 seconds warmup followed by 60 seconds measured simulation (total 70 seconds per iteration), across 3 independent iterations:

### Route 1: Full Hospital Level Navigation (`full_level`)
- Coverage: 18 waypoints traversed, 5 rooms cleared, 4 doors traversed
- Report Artifact: `docs/validation/fps_r17_perf_full_level.json`
- Run 1:
  - Measured Frames: 8,639 frames over 60.00 seconds
  - Average FPS: 143.98 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 7.24 ms
  - 99th Percentile (p99): 7.86 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 20.18 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)
- Run 2:
  - Measured Frames: 8,637 frames over 60.01 seconds
  - Average FPS: 143.94 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 7.26 ms
  - 99th Percentile (p99): 7.85 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 20.52 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)
- Run 3:
  - Measured Frames: 8,638 frames over 60.00 seconds
  - Average FPS: 143.97 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 7.26 ms
  - 99th Percentile (p99): 7.92 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 20.46 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)

### Route 2: Heavy Combat Simulation (`heavy_combat`)
- Coverage: 320 shots fired, 320 tracers spawned, 512 pellets simulated, 12 kills
- Report Artifact: `docs/validation/fps_r17_perf_heavy_combat.json`
- Run 1:
  - Measured Frames: 8,636 frames over 60.00 seconds
  - Average FPS: 143.94 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 7.24 ms
  - 99th Percentile (p99): 7.85 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 24.36 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)
- Run 2:
  - Measured Frames: 8,636 frames over 60.00 seconds
  - Average FPS: 143.94 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 7.27 ms
  - 99th Percentile (p99): 7.94 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 26.63 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)
- Run 3:
  - Measured Frames: 8,639 frames over 60.01 seconds
  - Average FPS: 143.97 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 10.15 ms
  - 99th Percentile (p99): 13.25 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 20.10 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)

### Route 3: Full Interactions Simulation (`full_interactions`)
- Coverage: 6 door swings, 2 fridge interactions, 2 gurney transitions
- Report Artifact: `docs/validation/fps_r17_perf_full_interactions.json`
- Run 1:
  - Measured Frames: 8,633 frames over 60.01 seconds
  - Average FPS: 143.87 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 13.39 ms
  - 99th Percentile (p99): 13.64 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 37.47 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)
- Run 2:
  - Measured Frames: 8,636 frames over 60.00 seconds
  - Average FPS: 143.93 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 7.28 ms
  - 99th Percentile (p99): 7.87 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 22.71 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)
- Run 3:
  - Measured Frames: 8,637 frames over 60.01 seconds
  - Average FPS: 143.93 FPS (target >= 60 FPS: PASSED)
  - Average Frame Time: 6.95 ms
  - 50th Percentile (p50): 6.94 ms
  - 95th Percentile (p95): 7.29 ms
  - 99th Percentile (p99): 8.30 ms (target <= 16.67 ms: PASSED)
  - Worst Frame Time: 26.29 ms
  - Frames > 50 ms: 0 frames (target == 0: PASSED)
  - Draw Calls: 48 calls/frame
  - Steady-State Heap Allocations: 0 bytes (target == 0: PASSED)

## 3. Findings Summary & Gate Status

- Average Framerate: Across all 9 runs, average framerate is ~143.9 FPS, consistently exceeding the 60.0 FPS real-time floor.
- 99th Percentile Frame Time: Worst p99 across all runs is 13.64 ms, strictly below the 16.67 ms budget.
- Frame Hitch Verification: 0 frames exceeded 50.0 ms across 77,731 measured frames.
- Memory Stability: 0 steady-state heap allocations detected during simulation across all runs; per-frame allocation hot-loops remain fully zero-alloc.
- Performance Gate (R17 / D19): Fully satisfied and CLOSED.

