# Master Project Roadmap, Separated Responsibilities & Definition of Done

## 1. Separation from `AGENT.md`

Per project architecture governance, this roadmap and its eight phase tasklists live exclusively under `docs/plan/`—completely separated from the constitutional rules in [`AGENT.md`](../../AGENT.md). Agents read `AGENT.md` for **how** code must be written, and read `docs/plan/` for **what** modules to build, **who** owns each responsibility, and **in what order** tasks execute.

---

## 2. The Eight Separated Engineering Responsibilities (Role Matrix)

To enable parallel multi-agent execution (`/teamwork` or subagent delegation) and prevent cross-domain coupling, every task in Phases 1–8 is assigned to **one primary owner role** with strict write-scope boundaries:

| Role Code | Role Title | Exclusive Write Ownership (`src/` & `data/`) | Explicitly Forbidden Scope |
| :--- | :--- | :--- | :--- |
| **`ROLE-INFRA`** | Build, Toolchain & CI Architect | `CMakeLists.txt`, `CMakePresets.json`, `cmake/`, `.agents/scripts/` | Engine subsystem business logic |
| **`ROLE-CORE`** | Core, Memory & Container Engineer | `src/main.c`, `src/core/`, `src/memory/`, `src/containers/` | SDL3 headers, rendering, gameplay, physics |
| **`ROLE-DATA`** | VFS, Config, Logging & `i18n` Engineer | `src/vfs/`, `src/config/`, `src/i18n/`, `src/log/`, `data/configs/`, `data/locales/` | Windowing, GPU calls, ECS systems |
| **`ROLE-PLAT`** | Platform, Input & Spatial Audio Engineer | `src/platform/`, `src/input/`, `src/audio/` | Direct ECS component storage, GPU shaders |
| **`ROLE-WORLD`** | Math, ECS, Scene & Asset Architect | `src/math/`, `src/ecs/`, `src/scene/`, `src/assets/`, `data/manifests/` | Direct `<SDL3/...>` calls, OS file calls |
| **`ROLE-RENDER`** | RHI, `SDL_GPU`, Camera & Render Pass Engineer | `src/renderer/`, `src/ui/`, `data/shaders/` | Physics solvers, raw OS filesystem access |
| **`ROLE-SIM`** | 2D/3D Physics & Gameplay Systems Engineer | `src/physics/`, `src/debug/`, `data/scenes/` | Low-level RHI backends, raw allocator internals |
| **`ROLE-QA`** | Test Framework, Mocks & Compliance Lead | `tests/framework/`, `tests/fixtures/`, `tests/<domain>/`, `tests/integration/` | Weakening production types or skipping gates |

---

## 3. End-to-End Phase Dependency Graph

```mermaid
flowchart TD
    P1["Phase 1: Ninja Build, Test Runner, Memory & Containers"]
    P2["Phase 2: VFS, Schema Config, Logger & Multi-Language i18n"]
    P3["Phase 3: SDL3 Platform, Clock, Action Input & Spatial Audio"]
    P4["Phase 4: Unified 2D/3D Math, Sparse-Set ECS, Scene & Assets"]
    P5["Phase 5: RhiDevice, SDL_GPU + MockRHI, Shaders & Unified Camera"]
    P6["Phase 6: 2D Render Passes (Sprites, Tilemaps, Localized UI) & 2D Physics"]
    P7["Phase 7: Replay, Telemetry, OOM/Stress Audits & 2D Vertical Slice"]
    P8["Phase 8: Zero-Refactor 3D Expansion (3D Meshes, Lighting & 3D Physics)"]

    P1 --> P2
    P2 --> P3
    P2 --> P4
    P3 --> P5
    P4 --> P5
    P5 --> P6
    P6 --> P7
    P7 --> P8
```

---

## 4. Phase Index & Milestone Deliverables

| Phase | Plan File | Primary Milestone Outcome |
| :--- | :--- | :--- |
| **Phase 1** | [`01_phase1_foundation_build_and_memory.md`](./01_phase1_foundation_build_and_memory.md) | Ninja presets compiling `-Werror`, custom test framework, zero-leak arenas/pools, `SlotMap`/`HashTable` |
| **Phase 2** | [`02_phase2_vfs_config_and_i18n.md`](./02_phase2_vfs_config_and_i18n.md) | `@config`/`@locales`/`@assets` VFS mounts, schema-validated configs, live UTF-8 `en-US` + `tr-TR` `i18n` |
| **Phase 3** | [`03_phase3_platform_sdl3_input_and_audio.md`](./03_phase3_platform_sdl3_input_and_audio.md) | Isolated SDL3 window/event/audio backends + headless mocks, fixed-step clock, `Axis1D/2D/3D` action input |
| **Phase 4** | [`04_phase4_math_ecs_and_assets.md`](./04_phase4_math_ecs_and_assets.md) | `Vec3`/`Quat`/`Mat4` + `Pose2D` bridge, Sparse-Set ECS + scheduler, reflection scene loader, asset registry |
| **Phase 5** | [`05_phase5_rhi_and_unified_render_core.md`](./05_phase5_rhi_and_unified_render_core.md) | `RhiDevice` over `SDL_GPU` + `MockRHI`, shader/material cache, Ortho+Perspective camera, 64-bit `RenderQueue` |
| **Phase 6** | [`06_phase6_2d_engine_systems_and_physics.md`](./06_phase6_2d_engine_systems_and_physics.md) | Instanced `SpriteBatchPass`, chunk-culled `TilemapPass`, localized `UiCanvasPass`, fixed-step `Physics2D` |
| **Phase 7** | [`07_phase7_tools_qa_and_2d_vertical_slice.md`](./07_phase7_tools_qa_and_2d_vertical_slice.md) | Input replay determinism, localized profiler HUD, 100k-entity stress/OOM sweeps, playable 2D reference demo |
| **Phase 8** | [`08_phase8_3d_expansion_architecture_plan.md`](./08_phase8_3d_expansion_architecture_plan.md) | Plug-in `Mesh3DLoader`, `StaticMeshPass`, `ForwardPbrPass`, `ShadowPass`, and `Physics3D` with zero core edits |
| **Phase 9** | [`09_phase9_engine_editor_unification.md`](./09_phase9_engine_editor_unification.md) | WPF editor hosts `engine.dll` in-process: one ECS scene, one renderer, one game runtime, engine-side Undo/Play, parity-tested standalone build |

---

## 5. Universal Definition of Done (DoD) Per Task Checkbox

A task checkbox (`- [ ]` -> `- [x]`) in Phases 1–8 **MUST NOT** be checked off until **all eight verification criteria** succeed simultaneously:

1. **Pairing & Granularity**: Every `.c` file has its matching `.h` file in the designated domain folder, and every created or modified file is **`<= 300` lines**.
2. **Zero Comments**: `0` occurrences of `//`, `/*`, `*/`, `#` script comments, or HTML comments exist anywhere.
3. **Zero Magic Values & Zero Hardcoding**: Every literal constant resides in `*_defs.h` via `#define` / `enum`; runtime values load from `@config://`; paths use `@*://` VFS URIs; user text resolves via `i18n`.
4. **Memory Hygiene**: Zero raw `malloc`/`free` calls; `Allocator *` injected everywhere; zero global/static mutable variables.
5. **3D-Readiness Preserved**: Spatial interfaces respect the unified `Vec3` / `Mat4` / `Ray3` / `RhiDevice` contract.
6. **4-Tier Test Suite Passing**: Matching `tests/<domain>/test_<module>.c` covers nominal, boundary/`NULL`, `FailingAllocator` OOM sweep, and `TrackingAllocator` `0`-byte leak audit.
7. **Ninja Clean Build**: `ninja -C build` finishes with `0` errors and `0` compiler warnings under `-Werror` / `/WX`.
8. **Automated Auditor Green**: `verify_compliance.ps1` reports `0` rule violations.
