---
name: dimension-agnostic-renderer-ecs
description: >-
  Architectural procedure for implementing 2D or 3D rendering passes, shaders, cameras,
  spatial queries, and ECS components/systems so 2D features run on the unified 3D-ready
  Vec3/Mat4/Ray3/RhiDevice backbone without hardcoding 2D constraints.
---

# Dimension-Agnostic Renderer & ECS Skill

Activate this skill whenever adding or modifying rendering passes, GPU pipelines, cameras, transforms, physics components, scene serialization tables, or ECS systems.

---

## 1. The Five Dimension-Agnostic Invariants

Before writing any spatial, rendering, or gameplay code, verify all five invariants:

1. **Canonical World Pose Is Always 3D**: Every spatial entity owns `Transform3DComponent` (`Vec3 position`, `Quat rotation`, `Vec3 scale`, `Mat4 world_matrix`). 2D systems read and write XY + Z-depth + Z-rotation exclusively through `math/transform2d_adapter.h` (`Pose2D`).
2. **Unified `CameraFrameUniforms`**: Shaders never hardcode 2D screen-pixel divisions (`pos / vec2(1280, 720)`). Every vertex shader multiplies world/local vertices by `CameraFrameUniforms.view_projection_matrix` (`Mat4`), whether driven by an Orthographic 2D camera or a Perspective 3D camera.
3. **Unified `AABB3` Frustum Culling & `Ray3` Picking**: Every renderable component computes a world `AABB3` (for 2D sprites/tilemaps, `min.z = z_depth - half_thickness`, `max.z = z_depth + half_thickness`) tested against `CameraFrameUniforms.world_frustum`. Mouse/touch picking always unprojects a `Ray3` via `camera_unproject_screen_to_ray3`.
4. **RHI-Only GPU Submission**: All rendering passes record commands into `RhiCmdList` via `RhiDevice` (`rhi_cmd_begin_render_pass`, `rhi_cmd_bind_pipeline`, `rhi_cmd_bind_vertex_buffer`, `rhi_cmd_draw_indexed`). Never call SDL3 `SDL_Renderer` 2D draw functions.
5. **Reflection-Registered POD Components**: Every new ECS component is a plain data struct with zero raw heap pointers (use `AssetHandle`, `EntityId`, or `StringId`), accompanied by a `ComponentReflectionDesc` table for automatic `.scene` serialization.

---

## 2. Step-by-Step Procedure: Adding a New Render Pass (2D or 3D)

1. **Define Constants & Vertex Layout (`*_defs.h`)**:
   - Declare vertex attribute offsets, binding slot indices, shader asset manifest keys, and batch capacities from `@config://renderer.cfg` schema keys.
2. **Implement `RenderPassVTable` (`src/renderer/passes_2d/<pass>.c` or `passes_3d/<pass>.c`)**:
   - `prepare_pass`: Query `EcsWorld` for matching components, cull `AABB3` against `CameraFrameUniforms.world_frustum`, allocate transient sort/batch arrays from `FrameArena`, and push 64-bit keys into `RenderQueue`.
   - `execute_pass`: Upload batched vertices/instances via staging ring buffer and emit minimal state-sorted draw calls to `RhiCmdList`.
   - `on_resize`: Recreate resolution-dependent render targets if owned by the pass.
   - `destroy_pass`: Release all `RhiBufferHandle` / `RhiPipelineHandle` resources cleanly.
3. **Verify Headlessly Over `MockRhiBackend`**:
   - Construct an `EcsWorld` in `tests/renderer/.../test_<pass>.c`, spawn visible and out-of-frustum entities, run `prepare_pass` + `execute_pass` against `MockRhiDevice`, and assert exact draw call counts, culled counts, bound pipeline handles, and `0` leaked RHI resources!

---

## 3. Step-by-Step Procedure: Adding a New ECS Component & System

1. Create `src/<domain>/<feature>_component.h` & `.c` (`<= 300` lines) exposing:
   - POD `typedef struct <Feature>Component { ... } <Feature>Component;`
   - `EngineResult <feature>_component_register(EcsWorld *world, SceneReflectionRegistry *reflection, ComponentTypeId *out_type_id);`
2. Create `src/<domain>/<feature>_system.h` & `.c` registering its callback into the appropriate deterministic `EcsPhase` (`ECS_PHASE_FIXED_PHYSICS_STEP`, `ECS_PHASE_VARIABLE_GAMEPLAY`, `ECS_PHASE_RENDER_EXTRACTION`), mutating entity structure solely through `EcsCommandBuffer`.
3. Write the 4-tier test suite verifying multi-entity iteration, `EcsCommandBuffer` deferred safety, `.scene` serialization roundtrip, and `0`-byte memory leaks.
