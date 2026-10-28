# Architecture 01: Engine Overview, Directory Topology & Layer Dependency DAG

## 1. Architectural Philosophy

The engine is a **Data-Oriented, Modular C17 Game Engine** built atop **SDL3** (`SDL_GPU`, `SDL_Events`, `SDL_AudioStream`) and compiled exclusively via **Ninja**. Every design decision enforces five core guarantees:

1. **Zero Hardcoding**: All runtime numbers come from external configs (`@config://`), all file locations resolve via Virtual File System mounts (`VfsContext`), and all human-readable text resolves dynamically via `i18n` locale catalogs (`@locales://`).
2. **Dimension-Agnostic Core (2D First, 3D Ready)**: Core math, transforms, cameras, ECS, raycasting, spatial audio, scene serialization, and the `RhiDevice` GPU layer speak unified 3D spatial primitives (`Vec3`, `Quat`, `Mat4`, `Ray3`, `AABB3`). Initial 2D systems (`SpriteBatchPass`, `TilemapPass`, `Physics2D`) operate cleanly on the `XY` plane using `Z` for hardware/sort depth, enabling Phase 8 3D rendering and physics without refactoring core modules.
3. **Strict Backend Isolation**: SDL3 headers never leak outside four backend directories, enabling 100% deterministic headless unit/integration tests via mock backends (`MockPlatform`, `MockRHI`, `MockAudio`, `MockVFS`).
4. **Micro-Modular File Granularity**: Every `.c` file pairs 1:1 with a `.h` file of the identical basename and never exceeds `300` lines.
5. **Deterministic Memory & Lifetimes**: Zero global mutable state and zero OS heap calls inside the per-frame game loop.

---

## 2. Canonical Repository Directory Topology

```text
gamengine/
├── AGENT.md
├── AGENTS.md
├── CMakeLists.txt
├── CMakePresets.json
├── .agents/
│   ├── hooks.json
│   ├── scripts/
│   │   └── stop_compliance_gate.ps1
│   └── skills/
│       ├── engine-module-scaffold/SKILL.md
│       ├── rule-compliance-auditor/SKILL.md
│       ├── sdl3-ninja-build-and-test/SKILL.md
│       ├── dimension-agnostic-renderer-ecs/SKILL.md
│       └── config-vfs-i18n-pipeline/SKILL.md
├── docs/
│   ├── INDEX.md
│   ├── rules/          (01..06 binding constitutional rulebooks)
│   ├── architecture/   (01..08 deep technical specifications)
│   └── plan/           (00..08 role-separated roadmap & tasklists)
├── data/
│   ├── bootstrap/      (mounts.cfg)
│   ├── configs/        (engine.cfg, memory.cfg, renderer.cfg, input.cfg, audio.cfg, physics.cfg)
│   ├── locales/        (en-US.loc, tr-TR.loc, locale_manifest.cfg)
│   ├── manifests/      (assets_core.manifest, shaders.manifest)
│   ├── shaders/        (compiled SPIR-V / DXIL / MSL + reflection descriptors)
│   └── scenes/         (declarative .scene files)
├── src/
│   ├── main.c          (<= 30 lines: delegates solely to core/engine_app.h)
│   ├── core/           (engine_app, engine_result, compiler_attributes, string_view, hash, clock)
│   ├── memory/         (allocator, os_memory_backend, arena, frame_arena, pool, tracking, failing)
│   ├── containers/     (handle, dense_array, slot_map, hash_table, string_intern, ring_buffer)
│   ├── vfs/            (vfs_context, vfs_path, backend_os, backend_archive, backend_mock)
│   ├── config/         (config_lexer, config_parser, config_store, config_schema, config_watcher)
│   ├── i18n/           (i18n_context, i18n_catalog, i18n_utf8, i18n_formatter, i18n_plural)
│   ├── log/            (log_context, log_sink_vfs, log_sink_memory)
│   ├── math/           (scalar, vec2, vec3, vec4, quat, mat4, aabb3, ray3, frustum, transform3d, adapter2d)
│   ├── platform/       (platform_window, platform_events, backend_sdl3/, backend_mock/)
│   ├── input/          (input_manager, input_device_state, input_action_map, input_binding_loader)
│   ├── audio/          (audio_engine, audio_mixer, audio_spatial3d, backend_sdl3/, backend_mock/)
│   ├── assets/         (asset_registry, asset_manifest, loader_texture, loader_shader, loader_font, loader_audio)
│   ├── ecs/            (ecs_world, ecs_entity_pool, ecs_sparse_set, ecs_query, ecs_command_buffer, ecs_scheduler)
│   ├── scene/          (scene_manager, scene_hierarchy, scene_serializer, property_reflection)
│   ├── renderer/
│   │   ├── rhi/                (rhi_device, rhi_types, rhi_cmd_list)
│   │   ├── backend_sdl_gpu/    (sdl_gpu_device, sdl_gpu_resources, sdl_gpu_pipeline, sdl_gpu_swapchain)
│   │   ├── backend_mock_rhi/   (mock_rhi_device, mock_rhi_recorder)
│   │   ├── core/               (camera_system, material_cache, render_queue, render_graph)
│   │   ├── passes_2d/          (sprite_batch_pass, tilemap_pass, debug_2d_pass)
│   │   └── passes_3d/          (static_mesh_pass, forward_lit_pass, shadow_pass, debug_3d_pass)
│   ├── ui/             (ui_context, ui_layout, ui_widget_tree, ui_text_shaper, ui_render_pass)
│   ├── physics/
│   │   ├── common/     (collision_layers, raycast_hit)
│   │   ├── physics_2d/ (world_2d, broadphase_grid_2d, narrowphase_2d, solver_2d)
│   │   └── physics_3d/ (world_3d, broadphase_bvh_3d, narrowphase_3d, solver_3d)
│   └── debug/          (telemetry_tracker, replay_recorder, profiler_overlay)
└── tests/
    ├── test_main.c
    ├── framework/      (test_runner, test_assertions, test_report)
    ├── fixtures/       (fixture_memory, fixture_vfs, fixture_headless_engine)
    ├── core/           (1:1 mirror of src/core/...)
    ├── ...             (1:1 mirror of every domain under src/)
    └── integration/    (end-to-end multi-subsystem pipeline suites)
```

---

## 3. Strict Layer Dependency Directed Acyclic Graph (DAG)

```mermaid
flowchart TD
    L7["Layer 7: Engine App & Scene Bootstrap (core/engine_app, debug)"]
    L6["Layer 6: Domain Passes & Gameplay Systems (passes_2d, passes_3d, ui, physics_2d, physics_3d)"]
    L5["Layer 5: World & Render Core (ecs, scene, assets, renderer/core)"]
    L4["Layer 4: Hardware Abstraction Interfaces (platform, input, audio, renderer/rhi)"]
    L3["Layer 3: Isolated SDL3 & Mock Backends (backend_sdl3, backend_sdl_gpu, backend_mock*)"]
    L2["Layer 2: Data & Localization Services (vfs, config, i18n, log)"]
    L1["Layer 1: Foundation Primitives (core types, memory, containers, math)"]

    L7 --> L6
    L6 --> L5
    L5 --> L4
    L4 -. "VTable Injection Only" .-> L3
    L3 --> L2
    L4 --> L2
    L5 --> L2
    L2 --> L1
```

### Layer Boundary Rules

- **Upward `#include` Prohibition**: Layer `N` may include headers only from Layer `<= N` (excluding sibling backend implementations in Layer 3, which are wired solely at bootstrap in Layer 7 via VTable factories).
- **Backend Opacity**: Layer 5 and Layer 6 interact strictly with `RhiDevice`, `PlatformWindow`, `AudioBackend`, and `InputManager`—never with `backend_sdl_gpu` or `backend_sdl3`.

---

## 4. Deterministic Engine Frame Lifecycle

1. **Bootstrap**: Parse CLI mount argument -> Initialize `OsMemoryBackend` + `PermanentArena` -> Mount `VfsContext` -> Load & schema-validate `ConfigStore` -> Load `I18nContext` active & fallback catalogs.
2. **Hardware Init**: Create `PlatformWindow` -> Initialize `RhiDevice` (`SDL_GPU` or `MockRHI`) -> Initialize `AudioEngine` -> Load `InputActionMap` bindings -> Register `AssetRegistry` loaders -> Construct `EcsWorld` & `RenderGraph`.
3. **Frame Loop**:
   - Reset `FrameArena` (`O(1)` pointer rewind).
   - Poll `PlatformEvents` -> Update `InputManager` action/axis states -> Process hot-reload notifications (`ConfigWatcher`, `AssetRegistry`, `I18nContext`).
   - Advance `TimeAccumulator`; execute `0..K` deterministic fixed-timestep ticks (`FixedPhysicsPhase`, `GameplayFixedPhase`).
   - Execute variable-rate `GameplayUpdatePhase`, `AnimationPhase`, `UiLayoutPhase`, and `TransformHierarchyPhase` (computing world `Mat4` matrices).
   - Execute `RenderExtractPhase` (culling `AABB3` against `Camera` `Frustum`, building sorted `RenderQueue` keys in `FrameArena`) -> Execute `RenderGraph` passes via `RhiDevice` -> Present swapchain.
4. **Shutdown**: Tear down subsystems in **strict reverse initialization order**, verifying `active_allocations == COUNT_ZERO`.
