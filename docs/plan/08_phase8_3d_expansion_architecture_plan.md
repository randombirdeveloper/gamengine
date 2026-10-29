# Phase 8 Tasklist: Zero-Refactor 3D Expansion Architecture & Execution Plan

## Phase 8 Objective

Prove and execute the engine's **2D-First, 3D-Ready** architectural guarantee: add 3D static/hierarchical meshes, 3D materials, directional/point lighting, shadow mapping, perspective camera controllers, and 3D rigid-body/raycast physics **purely by adding new modular files**—requiring **ZERO breaking edits** to Phases 1–6 core modules (`memory`, `vfs`, `config`, `i18n`, `math`, `ecs`, `scene_serializer`, `RhiDevice`, `CameraSystem`, `RenderQueue`, `AudioSpatial3D`, `InputManager`, or `UiCanvasPass`).

---

## Architectural Proof: What Remains 100% Untouched in Phase 8

| Existing Subsystem | Why Zero Refactoring Is Required for 3D |
| :--- | :--- |
| `math/` & `Transform3D` | Already stores `Vec3 position`, `Quat rotation`, `Vec3 scale`, `Mat4 world_matrix`, `AABB3`, `Ray3`, `Frustum` |
| `renderer/core/camera_system` | Already supports `CAMERA_PROJECTION_PERSPECTIVE` (`perspective_rh_zo`) and `Ray3` unprojection |
| `renderer/rhi/` & `backend_sdl_gpu/` | Already supports arbitrary `RhiVertexLayoutDesc`, depth-stencil attachments (`D32_FLOAT`), cubemaps, and 3D shaders |
| `ecs/` & `scene_serializer` | Dynamically registers new 3D components and `ComponentReflectionDesc` tables without modifying ECS or serializer |
| `input/` & `audio/` | Already supports `Axis3D` (`Vec3`) 6-DOF bindings and `Vec3` 3D listener/emitter spatialization |
| `ui/` & `passes_2d/` | Screen-space localized `UiCanvasPass` and world-space 2D sprite billboards continue running right on top of 3D scenes! |

---

## Track A — Responsibility: `ROLE-WORLD` (3D Mesh & Material Asset Loaders)

- [x] **`P8-T01` — 3D Vertex Format, Binary/glTF Mesh Asset Loader & `Material3D` Loader**
  - **Deliverables**:
    - `src/assets/mesh_3d_types.h` & `.c`
    - `src/assets/loader_mesh_3d.h` & `.c`
    - `src/assets/loader_material_3d.h` & `.c`
    - `src/assets/loader_cubemap.h` & `.c`
  - **Dependencies**: `P7-T07`.
  - **Responsibility Scope**: Register `ASSET_TYPE_MESH_3D`, `ASSET_TYPE_MATERIAL_3D`, and `ASSET_TYPE_CUBEMAP` loaders into `AssetRegistry`; upload interleaved/separate `Vertex3D` (`Vec3 pos`, `Vec3 normal`, `Vec4 tangent`, `Vec2 uv0`) + `uint32_t` index buffers and local `AABB3` bounds to `RhiDevice`.
  - **Mandatory Tests**: `tests/assets/test_loader_mesh_3d.c`, `test_loader_material_3d.c`, `test_loader_cubemap.c` (with `.h` pairs over `MockRhiBackend`).

---

## Track B — Responsibility: `ROLE-RENDER` (3D Render Passes & Lighting Pipeline)

- [ ] **`P8-T02` — 3D ECS Render Components (`StaticMesh3DComponent`, `Light3DComponent`, `SkyboxComponent`)**
  - **Deliverables**:
    - `src/renderer/passes_3d/passes_3d_defs.h`
    - `src/renderer/passes_3d/mesh_3d_component.h` & `.c`
    - `src/renderer/passes_3d/light_3d_component.h` & `.c`
  - **Dependencies**: `P8-T01`.
  - **Responsibility Scope**: Define POD 3D rendering components (Directional, Point, and Spot lights; submesh material overrides; shadow-casting flags) and register their `ComponentReflectionDesc` tables for declarative `.scene` loading.
  - **Mandatory Tests**: `tests/renderer/passes_3d/test_passes_3d_components.h` & `.c`.

- [ ] **`P8-T03` — Directional `ShadowDepthPass` & `StaticMeshOpaquePass` / `ForwardLitPass`**
  - **Deliverables**:
    - `src/renderer/passes_3d/shadow_depth_pass.h` & `.c`
    - `src/renderer/passes_3d/forward_lit_pass.h` & `.c`
    - `src/renderer/passes_3d/skybox_pass.h` & `.c`
    - `src/renderer/passes_3d/debug_3d_pass.h` & `.c`
    - Shaders under `data/shaders/mesh_forward_pbr.*`, `shadow_depth.*`, `skybox.*`.
  - **Dependencies**: `P8-T02`.
  - **Responsibility Scope**: Plug 3D passes into `RenderGraph` ahead of `SpriteBatchPass` (world billboards) and `UiCanvasPass` (localized HUD); frustum-cull `StaticMesh3DComponent` world `AABB3` boxes; sort front-to-back opaque / back-to-front transparent keys in `RenderQueue`; bind depth-stencil testing (`LESS_EQUAL`) and light uniform buffers.
  - **Mandatory Tests**: `tests/renderer/passes_3d/test_shadow_depth_pass.c`, `test_forward_lit_pass.c`, `test_skybox_pass.c` (with `.h` pairs asserting pipeline depth state and draw calls in `MockRhiBackend`).

---

## Track C — Responsibility: `ROLE-SIM` (3D Camera Controllers & 3D Physics World)

- [ ] **`P8-T04` — 3D Perspective Orbit / First-Person Camera Controller**
  - **Deliverables**: `src/renderer/passes_3d/camera_controller_3d.h` & `.c`.
  - **Dependencies**: `P3-T05`, `P5-T04`.
  - **Responsibility Scope**: Drive `(Transform3DComponent, CameraComponent [PERSPECTIVE])` from `InputManager` `Axis3D` movement and `Axis2D` look pitch/yaw quaternions using sensitivity and pitch-clamp limits from `@config://renderer.cfg`.
  - **Mandatory Tests**: `tests/renderer/passes_3d/test_camera_controller_3d.h` & `.c`.

- [ ] **`P8-T05` — Fixed-Timestep 3D Physics World (`DynamicBvh3D`, `Narrowphase3D`, `Solver3D`)**
  - **Deliverables**:
    - `src/physics/physics_3d/physics_3d_defs.h`
    - `src/physics/physics_3d/collider_3d_component.h` & `.c`
    - `src/physics/physics_3d/broadphase_bvh_3d.h` & `.c`
    - `src/physics/physics_3d/narrowphase_3d.h` & `.c`
    - `src/physics/physics_3d/solver_3d.h` & `.c`
    - `src/physics/physics_3d/world_3d.h` & `.c`
  - **Dependencies**: `P6-T06`, `P7-T07`.
  - **Responsibility Scope**: Dynamic `AABB3` BVH broadphase; Sphere, Box (`OBB3`), and Capsule narrowphase contact manifolds; 3D sequential impulse solver updating `Transform3DComponent` (`Vec3` + `Quat`); `Ray3` 3D raycasting returning the shared `PhysicsRayHit3D` struct and using shared `CollisionLayers` from `@config://physics.cfg`.
  - **Mandatory Tests**: 1:1 test suites under `tests/physics/physics_3d/`.

---

## Track D — Responsibility: `ROLE-QA` (Mixed 2D/3D Hybrid Verification Gate)

- [ ] **`P8-T06` — Hybrid 3D World + 2D Billboards + Localized 2D HUD Integration Suite**
  - **Deliverables**:
    - `data/scenes/vertical_slice_3d.scene`
    - `tests/integration/test_3d_expansion_zero_regression.h` & `.c`
  - **Dependencies**: `P8-T03`, `P8-T04`, `P8-T05`.
  - **Responsibility Scope**: Load `vertical_slice_3d.scene` alongside existing `vertical_slice_2d.scene` in the same test run; verify 100% of Phase 1–7 2D tests pass unmodified while 3D meshes, shadows, 3D physics raycasts, `Vec3` spatial audio, and `en-US`/`tr-TR` localized HUD render and simulate with `0` leaks and `0` rule violations.
