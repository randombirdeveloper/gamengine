# Phase 6 Tasklist: 2D Render Passes, Localized UI, Animation & 2D Physics Engine

## Phase 6 Objective

Deliver the complete, production-ready 2D game engine capabilities—instanced sprite batching, chunk-culled tilemaps, UTF-8 localized UI widgets, 2D sprite animation, and fixed-timestep 2D rigid-body/trigger physics—built cleanly atop the 3D-ready RHI, `Transform3D` (`Pose2D` adapter), and Sparse-Set ECS.

---

## Track A — Responsibility: `ROLE-RENDER` (2D Render Passes & Localized UI Engineer)

- [x] **`P6-T01` — Sprite Atlas Asset Loader & High-Throughput `SpriteBatchPass`**
  - **Deliverables**:
    - `src/assets/loader_sprite_atlas.h` & `.c`
    - `src/renderer/passes_2d/passes_2d_defs.h`
    - `src/renderer/passes_2d/sprite_component.h` & `.c`
    - `src/renderer/passes_2d/sprite_batch_pass.h` & `.c`
    - Shaders & manifest entries under `data/shaders/sprite_batch.*` and `data/manifests/shaders.manifest`.
  - **Dependencies**: `P5-T05`, `P5-T06`.
  - **Responsibility Scope**: Frustum-cull `(Transform3DComponent, Sprite2DComponent)` entities using `AABB3`, sort by 64-bit `RenderQueue` key (`Layer | Alpha | Z-Depth/Y-Sort | AtlasTexture`), upload dynamic vertex/instance batches via `FrameArena` staging into `RhiDevice`, and coalesce identical atlas textures into single indexed draw calls.
  - **Mandatory Tests**: `tests/renderer/passes_2d/test_sprite_batch_pass.h` & `.c` (asserting 1,000 same-atlas sprites coalesce into `1` draw call in `MockRhiBackend`).

- [x] **`P6-T02` — Chunk-Culled `TilemapPass` & Tilemap Asset Loader**
  - **Deliverables**:
    - `src/assets/loader_tilemap.h` & `.c`
    - `src/renderer/passes_2d/tilemap_component.h` & `.c`
    - `src/renderer/passes_2d/tilemap_pass.h` & `.c`
  - **Dependencies**: `P6-T01`.
  - **Responsibility Scope**: Partition multi-layer 2D tilemaps into spatial chunks (`chunk_size_tiles` from `@config://renderer.cfg`), cache static chunk vertex buffers on GPU, rebuild dirty chunks incrementally on tile mutation, and frustum-cull chunks via `AABB3` + `RhiTexture` `2D_ARRAY` sampling (zero UV seam bleeding).
  - **Mandatory Tests**: `tests/renderer/passes_2d/test_tilemap_pass.h` & `.c`.

- [x] **`P6-T03` — UTF-8 Text Shaper, Resolution-Independent UI Layout & `UiCanvasPass`**
  - **Deliverables**:
    - `src/ui/ui_defs.h`
    - `src/ui/ui_text_shaper.h` & `.c`
    - `src/ui/ui_layout.h` & `.c`
    - `src/ui/ui_widget_tree.h` & `.c`
    - `src/ui/ui_render_pass.h` & `.c`
  - **Dependencies**: `P2-T06`, `P3-T05`, `P5-T06`.
  - **Responsibility Scope**: Bind UI text nodes directly to `LOCALE_KEY_*` `StringId`s + `I18nParam` bindings (zero raw strings!); perform UTF-8 multi-byte word wrapping and kerning across Turkish and English glyphs; compute anchored flex/box layouts; render 9-slice panels and SDF/bitmap text in screen-space orthographic pass; re-layout automatically on `locale_generation` change or DPI resize.
  - **Mandatory Tests**: `tests/ui/test_ui_text_shaper.c`, `test_ui_layout.c`, `test_ui_widget_tree.c`, `test_ui_render_pass.c` (with `.h` pairs).

- [x] **`P6-T04` — Wireframe `Debug2DPass` (Colliders, `AABB3` Bounds & Raycast Vectors)**
  - **Deliverables**: `src/renderer/passes_2d/debug_2d_pass.h` & `.c`.
  - **Dependencies**: `P5-T05`.
  - **Responsibility Scope**: Batch line/circle/box debug primitives toggled via config/action flags without allocating outside `FrameArena`.
  - **Mandatory Tests**: `tests/renderer/passes_2d/test_debug_2d_pass.h` & `.c`.

---

## Track B — Responsibility: `ROLE-SIM` (2D Physics, Animation & Camera Controllers Engineer)

- [x] **`P6-T05` — Data-Driven 2D Sprite Frame & State-Machine Animation System**
  - **Deliverables**:
    - `src/renderer/passes_2d/sprite_animator.h` & `.c`
    - `src/assets/loader_animation_clip.h` & `.c`
  - **Dependencies**: `P4-T04`, `P6-T01`.
  - **Responsibility Scope**: Advance clip timelines loaded from `@assets://` descriptors, emit frame-event tags (e.g., triggering localized subtitles or `Vec3` spatial SFX at footstep frames), and update `Sprite2DComponent` atlas region handles.
  - **Mandatory Tests**: `tests/renderer/passes_2d/test_sprite_animator.h` & `.c`.

- [x] **`P6-T06` — Shared Collision Layer Matrix & Canonical `PhysicsRayHit3D` Contract**
  - **Deliverables**:
    - `src/physics/common/physics_common_defs.h`
    - `src/physics/common/collision_layers.h` & `.c`
    - `src/physics/common/raycast_hit.h` & `.c`
  - **Dependencies**: `P2-T04`, `P4-T02`.
  - **Responsibility Scope**: Load named 32-bit collision categories and symmetric mask matrices from `@config://physics.cfg`; define dimension-agnostic `PhysicsRayHit3D` (`EntityId`, `Vec3 point`, `Vec3 normal`, `float distance`) shared between 2D and Phase-8 3D physics.
  - **Mandatory Tests**: `tests/physics/common/test_collision_layers.h` & `.c`.

- [x] **`P6-T07` — Fixed-Timestep 2D Physics World (Broadphase, Narrowphase & Impulse Solver)**
  - **Deliverables**:
    - `src/physics/physics_2d/physics_2d_defs.h`
    - `src/physics/physics_2d/collider_2d_component.h` & `.c`
    - `src/physics/physics_2d/broadphase_grid_2d.h` & `.c`
    - `src/physics/physics_2d/narrowphase_2d.h` & `.c`
    - `src/physics/physics_2d/solver_2d.h` & `.c`
    - `src/physics/physics_2d/world_2d.h` & `.c`
  - **Dependencies**: `P4-T04`, `P6-T06`.
  - **Responsibility Scope**: Spatial hash broadphase; Circle, AABB2, and Convex Polygon SAT narrowphase; sequential impulse velocity/position solver; trigger enter/stay/exit event buffers; `Ray3`-projected 2D raycasts & shape-overlap queries; write solved poses back to canonical `Transform3DComponent` via `transform2d_adapter`.
  - **Mandatory Tests**: 1:1 test suites under `tests/physics/physics_2d/` verifying energy stability, tunneling bounds, trigger enter/exit transitions, and `0` heap allocations per step.

- [ ] **`P6-T08` — Smooth 2D Orthographic Camera Controller & `EngineApp` Runtime Loop Wiring**
  - **Deliverables**:
    - `src/renderer/passes_2d/camera_controller_2d.h` & `.c`
    - `src/core/engine_app.h` & `src/core/engine_app.c` (owned jointly with `ROLE-CORE`)
    - `src/main.c` (`<= 30` lines, owned by `ROLE-CORE`)
  - **Dependencies**: `P3-T05`, `P5-T05`, `P6-T03`, `P6-T07`.
  - **Responsibility Scope**: Deadzone/damped target follow, pixel-snap option, configurable world bounds, trauma shake from `@config://renderer.cfg`, and full deterministic bootstrap-to-shutdown lifecycle in `engine_app.c`.
  - **Mandatory Tests**: `tests/renderer/passes_2d/test_camera_controller_2d.h` & `.c`, `tests/core/test_engine_app.h` & `.c`.
