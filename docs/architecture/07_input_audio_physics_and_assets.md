# Architecture 07: Action-Mapped Input, Spatial Audio, Physics Seam & Asset Pipeline

## 1. Data-Driven Action & Axis Input Subsystem (`src/input/`)

Gameplay and UI systems **never** query hardware keys (`if (key_is_down(KEY_W))` is strictly prohibited!). Instead, raw `PlatformEvent` streams translate through a stack of data-driven **Input Contexts** loaded from `@config://input_bindings.cfg` (overlaid by `@user://input_overrides.cfg`).

### Input Architecture Layers (`<= 300` lines per file)

1. **`input_device_state.h` / `.c`**:
   - Tracks double-buffered (`current_frame`, `previous_frame`) digital and analog states for Keyboard scancodes, Mouse buttons/cursor/wheel deltas, Touch pointers, and up to `INPUT_MAX_GAMEPAD_SLOTS` hot-pluggable Gamepads (with radial deadzone filtering from config).
2. **`input_action_map.h` / `.c`**:
   - Evaluates logical `ActionId` (`StringId` interned from config, e.g., `ACTION_JUMP`, `ACTION_CONFIRM`) into `INPUT_TRIGGER_PRESSED`, `INPUT_TRIGGER_HELD`, `INPUT_TRIGGER_RELEASED`, and `Axis1D` (`float`), `Axis2D` (`Vec2` movement/aim), and **`Axis3D` (`Vec3` 6-DOF/3D camera flight or movement—3D-ready from Day 1!)**.
   - Supports **Input Context Stacking** (e.g., pushing `PauseMenuContext` blocks or consumes bindings before `GameplayContext`).
3. **`input_binding_loader.h` / `.c`**:
   - Loads/saves binding tables via `ConfigStore` and exposes `input_get_binding_locale_key(...)` so UI tutorials (`"Press {binding} to Interact"` / `"Etkilesim icin {binding} tusuna bas"`) display localized key/button names dynamically across `en-US`, `tr-TR`, keyboard, and gamepad!

---

## 2. 3D-Ready Spatial Audio Subsystem (`src/audio/`)

### Architecture

- **`AudioBackendVTable` (`audio_backend.h`)**: Implemented by `backend_sdl3/sdl_audio_backend.c` (using SDL3's `SDL_OpenAudioDeviceStream` + `SDL_PutAudioStreamData`) and `backend_mock/mock_audio_backend.c` (capturing mixed float PCM buffers for deterministic tests).
- **Hierarchical Mixing Buses (`audio_mixer.c`)**: Configurable bus graph (`Master` <- `Music`, `SFX`, `Voice`, `UI`, `Ambient`) with smooth per-sample gain ramping (eliminating audio clicks), pitch shifting, and loop points.
- **Dimension-Agnostic Spatialization (`audio_spatial3d.c`)**:
  - Listener pose and Emitter positions/velocities are expressed exclusively as `Vec3`!
  - Computes distance attenuation (inverse-clamped / linear curves from `@config://audio.cfg`) and stereo panning via listener right-vector dot product (`dot(to_emitter_unit, listener_right_unit)`).
  - In 2D games, `AudioListenerSystem` reads the active 2D camera's canonical `Transform3D` (`(cam_x, cam_y, listener_z_offset)`), giving natural stereo panning and distance falloff immediately while working unaltered in full 3D space later!

---

## 3. Decoupled 2D & 3D Physics Seam (`src/physics/`)

Physics math differs fundamentally between 2D (`1` scalar angular velocity, 2D polygon/circle manifolds) and 3D (`Vec3` angular velocity + `3x3` inertia tensor, 3D GJK/EPA manifolds). Attempting to run 2D arcade physics inside a heavy 3D rigid-body solver degrades 2D feel, whereas hardcoding 2D physics into core blocks 3D.

### Clean Solution: Shared Query/Layer Primitives + Independent ECS Physics Worlds

1. **`src/physics/common/`**:
   - `collision_layers.h` / `.c`: Loads named 32-bit collision layer masks and symmetric interaction matrices from `@config://physics.cfg`.
   - `raycast_hit.h` / `.c`: Canonical `PhysicsRayHit3D` (`EntityId entity`, `Vec3 hit_point`, `Vec3 surface_normal`, `float distance`, `uint32_t layer_mask`) used by both 2D and 3D queries!
2. **`src/physics/physics_2d/` (Built in Phase 6)**:
   - `broadphase_grid_2d.c`: Uniform spatial hash grid / dynamic AABB2 tree allocated in `SceneArena` + `FrameArena`.
   - `narrowphase_2d.c`: Exact Circle-Circle, AABB-AABB, Circle-AABB, and Convex Polygon SAT contact manifold generation.
   - `solver_2d.c`: Sequential impulse velocity + Baumgarte position solver + trigger enter/stay/exit event emission (`CollisionEvent2D` ring buffer).
   - Writes solved `(x, y)` and `rot_z` back into each entity's canonical `Transform3DComponent` via `transform2d_adapter`.
3. **`src/physics/physics_3d/` (Plug-in Extension in Phase 8)**:
   - Operates on `(Transform3DComponent, RigidBody3DComponent, Collider3DComponent)` in the exact same `ECS_PHASE_FIXED_PHYSICS_STEP` without touching `physics_2d`!

---

## 4. Manifest-Driven Polymorphic Asset Pipeline (`src/assets/`)

### Zero Hardcoded Filenames or Fixed Asset Lists

1. **`AssetManifest` (`asset_manifest.c`)**: Maps human-readable logical names (interned to `AssetId`) to VFS URIs (`@assets://...`), `AssetTypeId`, dependency lists, and content hashes.
2. **`AssetRegistry` (`asset_registry.c`)**:
   - Dispatches loading/unloading via a registered table of **`AssetLoaderVTable`** structs (`load_from_bytes`, `unload_resource`, `can_hot_reload`).
   - Tracks generation-indexed `AssetHandle` slots, reference counts, and load states (`UNLOADED`, `LOADING`, `READY`, `FAILED`).
3. **Extensible Loader Modules**:
   - Phase 4–6 Loaders: `loader_texture.c`, `loader_shader.c`, `loader_audio_wav.c`, `loader_font_atlas.c`, `loader_sprite_atlas.c`, `loader_tilemap.c`.
   - Phase 8 3D Loaders: `loader_mesh_3d.c`, `loader_material_3d.c`, `loader_cubemap.c`—registered into `AssetRegistry` via `asset_registry_register_loader(...)` with zero core modifications!
