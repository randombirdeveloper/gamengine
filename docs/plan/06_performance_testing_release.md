# Performance, Testing, and Release

## 1. Overview and Scope

Phase F establishes frame time performance budgets, profiling telemetry, automated test layers, and strict release gating for HospitalFPS.

## 2. Real-Time Performance Budget

Target: 60 FPS (16.67 ms total frame budget) on baseline reference hardware.

| Subsystem | Budget Allocation | Domain |
| :--- | :--- | :--- |
| Gameplay and AI Logic | 2.00 ms | CPU |
| Physics and Collision | 1.50 ms | CPU |
| Viewmodel and Rig Animation | 1.50 ms | CPU |
| Render Scene Extraction | 1.00 ms | CPU |
| UI Layout and Text Shaping | 0.50 ms | CPU |
| GPU Frame Render Time | 8.00 ms | GPU |
| Safety Reserve Margin | 2.17 ms | Margin |

Monitored frame telemetry:
- Frame time percentiles: p50, p95, and p99.
- Render pass timings via GPU query timers.
- Draw call counts and triangle throughput.
- Spatial culling rejection counts.
- Active AI raycast and pathfinding queries.
- Physics contact pairs and island solvers.
- Frame arena and linear allocator high-water marks.
- Active audio voice playback count.

Benchmark failure conditions:
- p99 frame duration exceeds 20.00 ms.
- Frame time degrades more than 10 percent from baseline.
- Any OS heap allocation occurs within steady-state frame loop.
- Any object or particle pool overflows and silently drops entities.

## 3. Seven-Tier Testing Pyramid

1. Unit Tests
   - Manifest, scene, and save schema migrations.
   - ABI query and capability negotiation contracts.
   - Objective state machines and encounter logic.
   - Ballistic formulas and throwable physics calculations.
   - AI perception angles and state transitions.
2. Boundary and Synthetic OOM Tests
   - Incremental allocation failure sweeps across every subsystem.
   - Corrupted, truncated, and oversized input payloads.
   - Stale generational handle dereference checks.
   - Fixed capacity boundary and overflow handling.
3. Integration Tests
   - Project load, scene mount, play start, and stop cycle.
   - Save file creation, cold shutdown, and reload state restoration.
   - Package build and execution smoke tests.
   - Strict isolation of HospitalFPS and Dungeon modules.
4. Deterministic Replay Tests
   - Full vertical slice walkthrough input stream playback.
   - Final world state and milestone frame hash verification.
   - Lethal encounter, respawn, and checkpoint replay fidelity.
5. Rendering Parity Tests
   - Deterministic visual parity between WPF Editor View and standalone client.
   - HUD typography, minimap radar, and sniper scope pixel verification.
6. Soak and Longevity Tests
   - 30-minute continuous playthrough of packaged HospitalFPS.
   - 10,000 rapid host create and destroy cycles.
   - Rapid scene reload and save-load stress loops.
7. Sanitizer and Compliance Gates
   - Clean compilation under -Werror and /WX.
   - Zero AddressSanitizer and UndefinedBehaviorSanitizer violations.
   - Zero memory leaks detected by TrackingAllocator.
   - Zero violations reported by verify_compliance.ps1.

## 4. Release Acceptance Criteria

- Windows x64 executable runs standalone without requiring external runtimes.
- HospitalFPS vertical slice is completable within 20-30 minutes.
- Packaged build contains zero Dungeon code, symbols, or assets.
- Standalone and Editor View pass bit-exact visual parity checks.
- All controls can be customized and tutorial prompts update dynamically.
- Checkpoints, save slots, and crash reports operate deterministically.
- 60 FPS performance budget holds across entire level flow.
- Every C17 source file complies with the 300-line ceiling and zero-comment rule.
- PROJECT_MEMORY.md is synchronized before final release commit.
