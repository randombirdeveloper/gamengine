# Phase 4 Tasklist: Unified 2D/3D Math, Sparse-Set ECS, Scene Serializer & Asset Pipeline

## Phase 4 Objective

Build the dimension-agnostic spatial and data-oriented simulation core: SIMD-aligned `Vec3`/`Quat`/`Mat4` math with ergonomic 2D-on-3D adapters, high-throughput Sparse-Set ECS, reflection-driven `.scene` serialization, and the polymorphic reference-counted Asset Pipeline.

---

## Track A — Responsibility: `ROLE-WORLD` (Math, ECS, Scene & Asset Architect)

- [x] **`P4-T01` — Scalar Math, Deterministic PRNG & Vector Primitives (`Vec2`, `Vec3`, `Vec4`)**
  - **Deliverables**:
    - `src/math/math_defs.h`
    - `src/math/scalar_ops.h` & `.c`
    - `src/math/random_pcg.h` & `.c`
    - `src/math/vec2.h` & `.c`
    - `src/math/vec3.h` & `.c`
    - `src/math/vec4.h` & `.c`
  - **Dependencies**: `P1-T05`.
  - **Responsibility Scope**: Zero-magic-literal mathematical primitives (`MATH_PI_F32`, `MATH_EPSILON_F32`, `MATH_HALF_F32` in `math_defs.h`) and reproducible seeded PCG32 random number generator replacing banned CRT `rand()`.
  - **Mandatory Tests**: 1:1 test suites under `tests/math/` verifying zero-vector normalization safety, orthogonality, and statistical determinism.

- [x] **`P4-T02` — `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum` & `Transform2DAdapter`**
  - **Deliverables**:
    - `src/math/quat.h` & `.c`
    - `src/math/mat4.h` & `.c`
    - `src/math/aabb3.h` & `.c`
    - `src/math/ray3.h` & `.c`
    - `src/math/frustum.h` & `.c`
    - `src/math/transform3d.h` & `.c`
    - `src/math/transform2d_adapter.h` & `.c`
  - **Dependencies**: `P4-T01`.
  - **Responsibility Scope**: Right-handed `[0, 1]` NDC `ortho_rh_zo` and `perspective_rh_zo` projection builders (matching `SDL_GPU`), Gribb-Hartmann frustum culling planes, `Ray3` vs Plane / `AABB3` / Sphere intersections, canonical `Transform3D`, and lossless `Pose2D <-> Transform3D` mapping.
  - **Mandatory Tests**: 1:1 test suites under `tests/math/` verifying matrix inversion, `slerp` antipodal stability, frustum corner inclusion, and 2D-to-3D roundtrip precision.

- [ ] **`P4-T03` — Sparse-Set ECS Storage, Entity Generation Pool & Multi-Component Query Engine**
  - **Deliverables**:
    - `src/ecs/ecs_defs.h`
    - `src/ecs/ecs_entity_pool.h` & `.c`
    - `src/ecs/ecs_sparse_set.h` & `.c`
    - `src/ecs/ecs_query.h` & `.c`
    - `src/ecs/ecs_world.h` & `.c`
  - **Dependencies**: `P1-T09`, `P2-T04`.
  - **Responsibility Scope**: Dynamic runtime registration of arbitrary 2D or 3D POD component structs (`size`, `alignment`), paged sparse-to-dense `O(1)` lookup, smallest-set-driven cache-linear multi-component `include`/`exclude` queries, sized initially from `@config://engine.cfg`.
  - **Mandatory Tests**: `tests/ecs/test_ecs_entity_pool.c`, `test_ecs_sparse_set.c`, `test_ecs_query.c`, `test_ecs_world.c` (with `.h` pairs).

- [ ] **`P4-T04` — Deferred `EcsCommandBuffer` & Deterministic Phase `EcsScheduler`**
  - **Deliverables**:
    - `src/ecs/ecs_command_buffer.h` & `.c`
    - `src/ecs/ecs_scheduler.h` & `.c`
  - **Dependencies**: `P4-T03`.
  - **Responsibility Scope**: Record structural entity/component additions and removals inside `FrameArena` during iteration and flush deterministically at phase boundaries across ordered `EcsPhase` stages.
  - **Mandatory Tests**: `tests/ecs/test_ecs_command_buffer.h` & `.c`, `tests/ecs/test_ecs_scheduler.h` & `.c`.

- [ ] **`P4-T05` — Non-Recursive Transform Hierarchy & Reflection-Driven Scene Serializer**
  - **Deliverables**:
    - `src/scene/scene_defs.h`
    - `src/scene/scene_hierarchy.h` & `.c`
    - `src/scene/property_reflection.h` & `.c`
    - `src/scene/scene_serializer.h` & `.c`
    - `src/scene/scene_manager.h` & `.c`
  - **Dependencies**: `P2-T03`, `P4-T02`, `P4-T04`.
  - **Responsibility Scope**: Topologically sorted parent-to-child `Mat4` world propagation (supporting mixed 2D and 3D nodes!) and generic `ComponentReflectionDesc` table-driven `.scene` loader/saver via VFS `@scenes://` with entity-ID remapping and schema version checks.
  - **Mandatory Tests**: `tests/scene/test_scene_hierarchy.c`, `test_property_reflection.c`, `test_scene_serializer.c`, `test_scene_manager.c` (with `.h` pairs).

- [ ] **`P4-T06` — Polymorphic `AssetRegistry`, Manifest Resolver & Hot-Reload Lifecycle**
  - **Deliverables**:
    - `src/assets/asset_defs.h`
    - `src/assets/asset_manifest.h` & `.c`
    - `src/assets/asset_registry.h` & `.c`
    - `src/assets/loader_raw_binary.h` & `.c`
    - `src/assets/loader_audio_wav.h` & `.c`
  - **Dependencies**: `P2-T02`, `P2-T03`.
  - **Responsibility Scope**: Resolve logical `AssetId` names through `@assets://` manifests, dispatch typed `AssetLoaderVTable` implementations, maintain reference counts + generation handles, and hot-swap modified assets in place without invalidating existing `AssetHandle`s.
  - **Mandatory Tests**: `tests/assets/test_asset_manifest.c`, `test_asset_registry.c`, `test_loader_audio_wav.c` (with `.h` pairs; testing ref-count zero unload, corrupt WAV headers, OOM sweeps).

---

## Track B — Responsibility: `ROLE-QA` (ECS & Scene Scale Verification)

- [ ] **`P4-T07` — Scene Roundtrip & 50,000-Entity Hierarchy Integration Test**
  - **Deliverables**: `tests/integration/test_ecs_scene_asset_roundtrip.h` & `.c`.
  - **Dependencies**: `P4-T05`, `P4-T06`.
  - **Responsibility Scope**: Deserialize a multi-level hierarchical `.scene` from `MockVfsBackend`, resolve referenced `AssetHandle`s, propagate `Transform3D` + `Pose2D` matrices across `50,000` entities, serialize back to VFS, assert bit-exact structural equivalence, and verify `0` leaked bytes on `SceneArena` reset.
