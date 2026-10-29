# Game Engine Project Memory Bank

## 1. Executive Project Summary

- **Engine Identity**: High-performance, modular ISO C17 (`-std=c17`) game engine with SDL3 platform/GPU backend and Ninja build system.
- **Architectural Philosophy**: 2D-First launch with 100% dimension-agnostic core (`Vec3`/`Mat4`, unified cameras, `SDL_GPU` RHI, Sparse-Set ECS, `Ray3` unprojection, 3D spatial audio).
- **Current Completion Status**: Phases 1 through 10 implemented and verified. Phase 10 3D render pass mesh submission and render queue isolation active.
- **Test Invariants**: 155 suites, 329 cases, 581,099 assertions passing (0 failures, 0 leaked bytes, 0 compiler warnings under `-Werror`).

---

## 2. Toolchain and Build Environment

- **C Compiler**: GCC 15.2.0 (`x86_64-w64-mingw32`, POSIX threads, UCRT).
- **Build Generator**: Ninja 1.13.2.
- **Toolchain Location**: `C:\Users\Syrox\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin`.
- **CMake**: Version 3.26+ at `C:\Program Files\CMake\bin\cmake.exe`.
- **Media / Hardware Layer**: SDL3 prebuilt MinGW binary distribution fetched via CMake `_deps/sdl3_mingw_prebuilt-src`.
- **Presets Defined** (`CMakePresets.json`):
  - `ninja-debug`: Debug build (`-g`), sanitizers off.
  - `ninja-asan-ubsan`: AddressSanitizer and UndefinedBehaviorSanitizer enabled.
  - `ninja-headless-ci`: Automated test suite in headless mode.
  - `ninja-release`: Optimized release build with IPO/LTO.
- **Primary Commands**:
  - Build: `ninja -C build/ninja-debug`
  - Test: `ctest --test-dir build/ninja-debug --output-on-failure`
  - Test Binary: `.\build\ninja-debug\engine_test_runner.exe`
  - Compliance: `powershell -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`

---

## 3. Subsystem Domain Topology

```
src/
├── main.c                     (Bootstrap entrypoint <= 30 lines)
├── core/                      (App lifecycle, EngineResult, string_view, fnv1a, clocks)
├── memory/                    (Allocators: OS, Tracking, Failing, Arena, Frame, Pool, Freelist)
├── containers/                (Handle, DenseArray, SlotMap, HashTable, StringIntern, RingBuffer)
├── math/                      (Vec2/3/4, Quat, Mat4, AABB3, Ray3, Frustum, Transform3D, Transform2D)
├── log/                       (LogContext, LogSinkMemory, LogSinkVfs)
├── vfs/                       (VFS path routing, OS/Archive/Mock backends, mount tables)
├── config/                    (Lexer, parser, schema validation, typed store, live reload)
├── i18n/                      (UTF-8 validator, plural rules, translation catalogs, formatter)
├── platform/                  (Windowing, events, SDL3 backend, Mock platform)
├── input/                     (Device state, action mappings, config loader, input manager)
├── audio/                     (Mixer, 3D spatializer, audio engine, SDL3 & Mock backends)
├── renderer/
│   ├── rhi/                   (RhiDevice abstraction, command lists, pipeline states)
│   ├── backend_sdl_gpu/       (SDL_GPU device, pipelines, resources, swapchains, transfers, executor)
│   ├── backend_mock_rhi/      (Headless MockRHI device, recorder, mock buffers)
│   ├── core/                  (CameraSystem, MaterialCache, RenderQueue, RenderGraph)
│   ├── passes_2d/             (SpriteBatch, Tilemap, Debug2D, SpriteAnimator, Camera2D)
│   └── passes_3d/             (Mesh3D, Light3D, ShadowDepth, ForwardLit, Skybox, Debug3D, Camera3D)
├── ui/                        (Text shaper, anchor layout, widget tree, UI render pass)
├── physics/
│   ├── common/                (Collision layers, raycast hit structures)
│   ├── physics_2d/            (Collider2D, BroadphaseGrid2D, Narrowphase2D, Solver2D, World2D)
│   └── physics_3d/            (Collider3D, BroadphaseBVH3D, Narrowphase3D, Solver3D, World3D)
├── ecs/                       (SparseSet, EntityPool, Query, CommandBuffer, Scheduler, World)
├── scene/                     (Property reflection, hierarchy, serializer, manager)
├── assets/                    (Manifest, registry, loader table, 10 asset format loaders)
└── debug/                     (Telemetry tracker, profiler overlay, replay recorder/player)
```

---

## 4. Module Inventory by Directory

| Domain | C Files | H Files | Key Modules |
| :--- | :--- | :--- | :--- |
| `src/core` | 6 | 13 | `engine_app`, `engine_result`, `string_view`, `hash_fnv1a`, `clock_source`, `time_accumulator` |
| `src/memory` | 8 | 9 | `allocator`, `os_memory_backend`, `tracking_allocator`, `failing_allocator`, `linear_arena`, `frame_arena`, `pool_allocator`, `freelist_allocator` |
| `src/containers` | 6 | 12 | `handle`, `dense_array`, `slot_map`, `hash_table`, `string_intern`, `ring_buffer` |
| `src/math` | 12 | 13 | `scalar_ops`, `random_pcg`, `vec2`, `vec3`, `vec4`, `quat`, `mat4`, `aabb3`, `ray3`, `frustum`, `transform3d`, `transform2d_adapter` |
| `src/log` | 3 | 4 | `log_context`, `log_sink_memory`, `log_sink_vfs` |
| `src/vfs` | 7 | 8 | `vfs_path`, `vfs_backend`, `vfs_backend_os`, `vfs_backend_archive`, `vfs_backend_mock`, `vfs_archive_format`, `vfs_context` |
| `src/config` | 6 | 8 | `config_lexer`, `config_parser`, `config_schema`, `config_number`, `config_store`, `config_watcher` |
| `src/i18n` | 6 | 7 | `i18n_utf8`, `i18n_plural`, `i18n_catalog`, `i18n_manifest`, `i18n_formatter`, `i18n_context` |
| `src/platform` | 5 | 7 | `platform_window`, `platform_events`, `sdl3_platform_backend`, `sdl3_event_translator`, `mock_platform_backend` |
| `src/input` | 4 | 5 | `input_device_state`, `input_action_map`, `input_binding_loader`, `input_manager` |
| `src/audio` | 6 | 7 | `audio_backend`, `audio_mixer`, `audio_spatial3d`, `audio_engine`, `sdl3_audio_backend`, `mock_audio_backend` |
| `src/renderer` | 33 | 43 | RHI, SDL_GPU, MockRHI, camera system, render graph, 2D passes (sprite, tilemap), 3D passes (mesh, light, shadow, forward, skybox) |
| `src/ui` | 4 | 5 | `ui_text_shaper`, `ui_layout`, `ui_widget_tree`, `ui_render_pass` |
| `src/physics` | 12 | 15 | Common collision layers, 2D physics (grid, narrow, solver, world), 3D physics (BVH, narrow, solver, world) |
| `src/ecs` | 6 | 7 | `ecs_sparse_set`, `ecs_entity_pool`, `ecs_query`, `ecs_command_buffer`, `ecs_scheduler`, `ecs_world` |
| `src/scene` | 4 | 5 | `property_reflection`, `scene_hierarchy`, `scene_serializer`, `scene_manager` |
| `src/assets` | 15 | 23 | `asset_manifest`, `asset_registry`, `asset_loader_table`, 10 asset loaders (texture, atlas, shader, wav, tilemap, mesh_3d, etc.) |
| `src/debug` | 4 | 5 | `telemetry_tracker`, `profiler_overlay`, `replay_recorder`, `replay_player` |

---

## 5. External Assets and Configuration Maps

- **Mount Table**: `data/bootstrap/mounts.cfg` (`@config`, `@locales`, `@assets`, `@user`, `@save`).
- **Configuration Files** (`data/configs/`):
  - `engine.cfg`: Core loop, window size, headless flag, tick rate.
  - `audio.cfg`: Master volume, channel count, device settings.
  - `input_bindings.cfg`: Keyboard, mouse, gamepad action mappings.
  - `memory.cfg`: Default arena and pool size budgets.
  - `physics.cfg`: 2D/3D fixed timestep, gravity, solver iteration limits.
  - `renderer.cfg`: VSync, resolution, RHI backend selection, MSAA.
  - `user.cfg`: User overrides and player preferences.
- **Locales** (`data/locales/`):
  - `en-US.loc`, `tr-TR.loc`, indexed by `locale_manifest.cfg`.
- **Manifests** (`data/manifests/`):
  - `shaders.manifest`: Shader stage bindings and layouts.
  - `vertical_slice.manifest`: Composite demo asset bindings.
- **Scenes** (`data/scenes/`):
  - `vertical_slice_2d.scene`: Playable 2D vertical slice scene.
  - `vertical_slice_3d.scene`: Hybrid 3D expansion reference scene.
- **Shaders** (`data/shaders/`):
  - `sprite_batch.vert.glsl` / `sprite_batch.frag.glsl`
  - `shadow_depth.vert.glsl` / `shadow_depth.frag.glsl`
  - `mesh_forward_pbr.vert.glsl` / `mesh_forward_pbr.frag.glsl`
  - `skybox.vert.glsl` / `skybox.frag.glsl`

---

## 6. Mandatory Constitutional Invariants

1. **Zero Comments**: Absolute prohibition of `//`, `/*`, `*/`, `#` comments in scripts, or HTML comments in Markdown.
2. **300-Line Ceiling**: Every `.c`, `.h`, `.md`, `.cmake`, or `.ps1` file must be `<= 300` physical lines.
3. **1:1 Pairing**: Every `.c` file has an identically named `.h` file in the same directory (except `src/main.c`).
4. **1:1 Test Mirror**: Every `src/<domain>/<module>.c` must have `tests/<domain>/test_<module>.c` and `.h`.
5. **Zero Magic Literals**: All numbers, strings, and masks live in `*_defs.h` via `#define` or `enum`.
6. **Allocator Injection**: Zero direct OS heap calls (`malloc`/`free`) outside `os_memory_backend.c`.
7. **SDL3 Isolation**: `<SDL3/...>` only allowed in `backend_sdl3` and `backend_sdl_gpu` folders.
8. **Dimension Agnosticism**: Core interfaces remain 3D-ready (`Vec3`, `Quat`, `Mat4`, `Ray3`, `RhiDevice`).
9. **Automatic Git Commit**: Every modifying turn must pass compliance and create an atomic Conventional Commit.

---

## 7. Memory Maintenance and Update Protocol

To ensure token efficiency across agent sessions without repeated full-repo file scans:

1. **Turn Kickoff (Read First)**: Read `PROJECT_MEMORY.md` immediately upon starting a turn to acquire full architectural context.
2. **Avoid Redundant Scans**: Do not execute recursive filesystem discovery or search loops when answers already exist in this memory bank.
3. **Turn Completion (Update & Sync)**: When any module, file, config, test, or milestone is created, altered, or deleted:
   - Update line counts, file metrics, or module tables in `PROJECT_MEMORY.md`.
   - Update test suite metrics (`155` suites / `329` cases) if tests are added.
   - Keep `PROJECT_MEMORY.md` under the strict `300`-line limit.
   - Commit `PROJECT_MEMORY.md` alongside code changes in the turn's atomic Git commit.
