# Rule Module 05: 2D-First / 3D-Ready Agnosticism, SDL3 Encapsulation & Ninja Build Law

## 1. Scope and Binding Force

This module mandates how the engine launches as a complete 2D game engine without hardcoding 2D architectural ceilings, enforces strict SDL3 encapsulation behind hardware abstraction layers, and locks all builds to Ninja.

---

## 2. The 2D-First, 3D-Ready Dimension-Agnostic Law

The engine begins production with 2D rendering, 2D sprites/tilemaps, and 2D physics, **but core engine contracts must never assume a 2D-only universe**. Adding 3D meshes, perspective cameras, 3D lighting, and 3D physics in later phases must require **only adding new modules—never rewriting existing core interfaces**.

### MUST DO

- **MUST DO [DIM-M01]**: Represent all canonical world-space transforms, scene-graph hierarchies, camera poses, raycasts, culling volumes, and audio listener/emitter coordinates in **3D spatial types**:
  - Canonical World Transform: `Vec3 position`, `Quat orientation`, `Vec3 scale`, cached `Mat4 local_to_world`.
  - Canonical Bounds & Picking: `AABB3` world bounds and `Ray3` (`Vec3 origin`, `Vec3 direction_unit`) for screen-to-world picking and spatial queries.
  - 2D Ergonomic Adapter Layer: Provide `Transform2DAdapter` helpers (`transform_set_2d_pose(transform, Vec2 xy_pos, float z_layer_depth, float rotation_z_radians, Vec2 xy_scale)`) that populate the canonical 3D transform cleanly on the `XY` plane while utilizing `Z` for continuous hardware/sort depth!
- **MUST DO [DIM-M02]**: Build a unified `CameraComponent` and `CameraMatrices` pipeline supporting `CAMERA_PROJECTION_ORTHOGRAPHIC` (for 2D pixel/world views and isometric scenes) and `CAMERA_PROJECTION_PERSPECTIVE` (for 3D FOV views), both outputting identical `Mat4 view`, `Mat4 projection`, and `Mat4 view_projection` uniform buffers to shaders.
- **MUST DO [DIM-M03]**: Architect rendering atop a **Render Hardware Interface (`RhiDevice`)** backed by SDL3's modern `SDL_GPUDevice` pipeline API (vertex/index buffers, uniform/storage buffers, programmable vertex/fragment/compute shaders, depth-stencil state, pipeline objects, and render passes) rather than locking the renderer to 2D-only `SDL_Renderer` draw calls.
- **MUST DO [DIM-M04]**: Implement 2D rendering (`SpriteBatchPass`, `TilemapPass`, `UiCanvasPass`, `Debug2DPass`) as modular **Render Passes** registered into the `RenderGraph`. Future 3D passes (`StaticMeshPass`, `ShadowMapPass`, `ForwardPbrPass`, `SkyboxPass`) register into the exact same `RenderGraph` and `RhiDevice`.
- **MUST DO [DIM-M05]**: Keep ECS (`EcsWorld`), Asset Registry (`AssetRegistry`), Input (`InputAxis1D` / `InputAxis2D` / `InputAxis3D`), Spatial Audio (`Vec3` pose), and Scene Serialization 100% dimension-neutral via dynamic component/asset type registration.
- **MUST DO [DIM-M06]**: Isolate 2D physics inside `src/physics/physics_2d/` behind clean ECS system phases so `src/physics/physics_3d/` can run either instead of or alongside `physics_2d` via scene config without conflicting symbols.

### PROHIBITED

- **PROHIBITED [DIM-P01]**: Hardcoding `(float x, float y)` into `SceneNode`, `Camera`, `RhiDevice`, `AudioListener`, `RenderQueue`, or `RayPicker` public interfaces.
- **PROHIBITED [DIM-P02]**: Calling 2D-only `SDL_RenderTexture`, `SDL_RenderFillRect`, or fixed-function 2D blitting APIs inside the engine renderer pipeline.
- **PROHIBITED [DIM-P03]**: Assuming fixed 2D vertex formats inside the RHI; vertex layouts (`RhiVertexLayoutDesc`) must be declarative data structs so `Vertex2DSprite` and `Vertex3DPbrMesh` use the exact same pipeline creation API.
- **PROHIBITED [DIM-P04]**: Disabling or omitting depth-buffer (`D24S8` / `D32F`) support in the RHI swapchain and render-pass descriptors; depth attachment configuration must be data-driven from day one.

---

## 3. Strict SDL3 Platform & Backend Encapsulation

### MUST DO

- **MUST DO [DIM-M07]**: Confine `#include <SDL3/...>` strictly to four isolated backend implementation folders:
  1. `src/platform/backend_sdl3/` (Window creation, display enumeration, event pumping, clipboard, high-res timer counter, OS base paths).
  2. `src/renderer/backend_sdl_gpu/` (`SDL_GPUDevice`, swapchain acquisition, GPU buffers, textures, shaders, command buffers).
  3. `src/audio/backend_sdl3/` (`SDL_AudioStream` device output callback/queueing).
  4. `src/vfs/backend_sdl3_storage/` (Optional `SDL_IOStream` / `SDL_Storage` adapter behind `VfsBackend`).
- **MUST DO [DIM-M08]**: Translate all SDL3 types (`SDL_Event`, `SDL_Scancode`, `SDL_GamepadButton`, `SDL_GPUTextureFormat`, `SDL_WindowFlags`) immediately at the backend boundary into engine-owned `enum`s and `struct`s (`PlatformEvent`, `KeyCode`, `GamepadButton`, `RhiTextureFormat`).
- **MUST DO [DIM-M09]**: Provide a matching headless mock backend (`backend_mock/`) for Platform, RHI, and Audio so 100% of engine and gameplay tests run deterministically without initializing a physical GPU, monitor, or audio device.

### PROHIBITED

- **PROHIBITED [DIM-P05]**: Including `<SDL3/SDL.h>` or `<SDL3/SDL_gpu.h>` in any public engine header (`.h`) or in any non-backend `.c` file (`core`, `memory`, `math`, `config`, `i18n`, `ecs`, `scene`, `assets`, `physics`, `ui`, `renderer/passes_*`).
- **PROHIBITED [DIM-P06]**: Mixing legacy SDL2 APIs, macros, or header names (`SDL2/SDL.h`, `SDL_Init` returning `< 0` instead of SDL3's `bool` convention!). All SDL backend code must follow strict **SDL3** semantics where boolean-returning SDL3 calls check `!SDL_Function(...)`.

---

## 4. Mandatory Ninja Build System Law

### MUST DO

- **MUST DO [DIM-M10]**: Use **Ninja** as the sole build execution engine for every build configuration (`debug`, `release`, `asan_ubsan`, `coverage`).
- **MUST DO [DIM-M11]**: Lock CMake presets in `CMakePresets.json` strictly to `"generator": "Ninja"` and export `CMAKE_EXPORT_COMPILE_COMMANDS ON` for static analysis tools.
- **MUST DO [DIM-M12]**: Structure CMake modularly with static library targets per domain (`engine_core`, `engine_memory`, `engine_vfs`, `engine_config`, `engine_i18n`, `engine_math`, `engine_ecs`, `engine_rhi`, `engine_renderer_2d`, `engine_input`, `engine_audio`, `engine_physics_2d`) enforcing explicit `target_link_libraries` visibility (`PUBLIC` / `PRIVATE`) so illegal cross-layer includes fail at compile time!
- **MUST DO [DIM-M13]**: Wire a mandatory Ninja pre-build or custom verification target (`compliance_audit`) that executes the rule compliance checker automatically during `ninja` builds.

### PROHIBITED

- **PROHIBITED [DIM-P07]**: Generating or committing Visual Studio `.sln`/`.vcxproj`, Makefiles, Xcode projects, or running raw `gcc`/`clang`/`cl` commands manually outside Ninja.
- **PROHIBITED [DIM-P08]**: Using `file(GLOB ...)` or `file(GLOB_RECURSE ...)` in `CMakeLists.txt`; every `.c` and `.h` file must be listed explicitly in its domain target definition for deterministic Ninja dependency graphs.
