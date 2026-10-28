# Rule Module 03: Modularity, 1:1 `.h`/`.c` Pairing, Struct Architecture & Zero Global State

## 1. Scope and Binding Force

This module enforces directory modularization, strict `.h`/`.c` file pairing, header encapsulation, struct-centric data and interface design, and the complete prohibition of global mutable state.

---

## 2. Domain Directory Modularity

### MUST DO

- **MUST DO [MOD-M01]**: Organize all engine source files into cohesive domain subdirectories under `src/` and mirror the exact same directory hierarchy under `tests/`:
  - `src/core/`, `src/memory/`, `src/vfs/`, `src/config/`, `src/i18n/`, `src/math/`, `src/platform/`, `src/ecs/`, `src/assets/`, `src/renderer/rhi/`, `src/renderer/passes_2d/`, `src/renderer/passes_3d/`, `src/input/`, `src/audio/`, `src/physics/`, `src/scene/`, `src/ui/`, `src/debug/`.
- **MUST DO [MOD-M02]**: Respect a strict Directed Acyclic Graph (DAG) of layer dependencies. Lower-level foundational layers (`core`, `memory`, `math`, `vfs`, `config`, `i18n`) must **never** `#include` or depend upon higher-level engine layers (`ecs`, `renderer`, `physics`, `scene`, `ui`).

### PROHIBITED

- **PROHIBITED [MOD-P01]**: Dumping miscellaneous files into root `src/` or creating catch-all "god folders" or "god files" (`utils.c`, `helpers.c`, `common.c`, `misc.c`, `engine_everything.c`). Every utility must belong to a specific named domain (`math/scalar_ops.c`, `core/string_view.c`, `core/hash_fnv1a.c`).
- **PROHIBITED [MOD-P02]**: Introducing circular dependencies between two domain folders or two headers.

---

## 3. Strict 1:1 `.h` and `.c` Pairing & Header Hygiene

### MUST DO

- **MUST DO [MOD-M03]**: Pair every implementation file `src/<domain>/<module_name>.c` with an identically named public header `src/<domain>/<module_name>.h` in the exact same directory.
  - *Sole Permitted Entrypoint Exception*: `src/main.c` (`<= 30` lines) serves strictly as the executable `main(int argc, char **argv)` entry wrapper calling `engine_app_run(argc, argv)` declared in `src/core/engine_app.h` / `src/core/engine_app.c`.
  - *Constant/Type Definition Headers*: Pure declarative headers suffixed with `_defs.h` or `_types.h` (e.g., `input_defs.h`) are permitted ONLY when they contain strictly `#define` constants, `enum` declarations, and data `typedef struct` declarations—zero function definitions and zero mutable objects.
- **MUST DO [MOD-M04]**: Make `src/<domain>/<module_name>.h` the **very first `#include`** inside `src/<domain>/<module_name>.c`. This mechanically proves that every header is self-contained and compiles without hidden transitive include ordering.
- **MUST DO [MOD-M05]**: Wrap every `.h` file in standard ISO C include guards (`#ifndef DOMAIN_MODULE_NAME_H` / `#define DOMAIN_MODULE_NAME_H` / `#endif`) with **no trailing comment** after `#endif`.
- **MUST DO [MOD-M06]**: Minimize header coupling by using forward struct declarations (`typedef struct VfsContext VfsContext;`) in `.h` files whenever only pointers or opaque handles are referenced in function signatures, placing full `#include` directives inside `.c` files.

### PROHIBITED

- **PROHIBITED [MOD-P03]**: Placing non-declarative executable code, `static inline` functions exceeding `10` lines, or variable definitions inside `.h` files.
- **PROHIBITED [MOD-P04]**: Exposing private helper functions in `.h` files; every internal helper inside a `.c` file must be declared `static`.
- **PROHIBITED [MOD-P05]**: Including `<windows.h>`, `<SDL3/SDL.h>`, or third-party vendor headers inside public engine `.h` files.

---

## 4. Struct-Centric Clean Architecture

### MUST DO

- **MUST DO [MOD-M07]**: Model every engine concept explicitly through three distinct `struct` archetypes:
  1. **Opaque Context Structs (Subsystem Owners)**: Declared as incomplete types in `.h` (`typedef struct InputManager InputManager;`) and defined completely inside `.c`. Callers interact strictly via lifecycle and operation functions taking `InputManager *` (or `const InputManager *` for read-only queries) as the first parameter.
  2. **Plain-Old-Data (POD) Value & Configuration Structs**: Transparent value structs (`Vec3`, `Mat4`, `TransformComponent`, `SpriteDrawCmd`, `InputManagerConfig`) containing zero hidden ownership pointers, trivially copyable and deterministic in memory layout.
  3. **Polymorphic VTable Interface Structs**: Explicit structs of function pointers paired with a `void *backend_state` pointer (`Allocator`, `RhiDevice`, `VfsBackend`, `AudioBackend`, `AssetLoaderVTable`) enabling clean runtime swapping between SDL3 backends, headless test mocks, and future 3D backends without `#ifdef` spaghetti!
- **MUST DO [MOD-M08]**: Pass input configuration bundles via `const <Module>Config *config` structs whenever a function would otherwise require more than `4` parameters.
- **MUST DO [MOD-M09]**: Reference cross-subsystem owned resources (textures, buffers, entities, audio clips, locales, physics bodies) via strongly typed **Generation-Indexed Handle Structs** (`typedef struct TextureHandle { uint32_t slot_index; uint32_t generation; } TextureHandle;`) rather than raw C pointers that risk dangling on array reallocation or hot-reload.

### PROHIBITED

- **PROHIBITED [MOD-P06]**: Functions accepting `6` or more loose positional arguments; group cohesive parameters into an explicit typed `struct`.
- **PROHIBITED [MOD-P07]**: Untyped `void *` dictionary bags or stringly-typed runtime lookups in hot paths where strongly typed structs or handle tables apply (`void *user_data` is permitted strictly inside VTable backend/callback closures).

---

## 5. Zero Global Mutable State Law

### MUST DO

- **MUST DO [MOD-M10]**: Instantiate all engine subsystems inside an explicit top-level `EngineContext` struct owned by `engine_app.c` and inject only the specific subsystem pointers each module requires (Principle of Least Privilege).
- **MUST DO [MOD-M11]**: Ensure every subsystem can be instantiated **multiple times concurrently in the same process** so unit tests can run isolated engine/world/renderer instances side by side without state interference.

### PROHIBITED

- **PROHIBITED [MOD-P08]**: Declaring any mutable global variable at file scope (`static InputManager g_input;` or `extern EngineContext g_engine;`) anywhere in the codebase.
- **PROHIBITED [MOD-P09]**: Declaring mutable `static` local variables inside functions (`static int counter = ...;`). Only `static const` compile-time read-only lookup tables are permitted.

---

## 6. Reference Pattern: Opaque Context + VTable Struct Design

`src/audio/audio_backend.h`:

```c
#ifndef AUDIO_AUDIO_BACKEND_H
#define AUDIO_AUDIO_BACKEND_H

#include <stdint.h>
#include "core/engine_result.h"
#include "math/vec3.h"

typedef struct AudioBusConfig {
    uint32_t sample_rate_hz;
    uint32_t channel_count;
    float initial_gain_normalized;
} AudioBusConfig;

typedef struct AudioBackendVTable {
    EngineResult (*open_device)(void *backend_state, const AudioBusConfig *config);
    EngineResult (*close_device)(void *backend_state);
    EngineResult (*set_listener_pose)(
        void *backend_state,
        Vec3 world_position,
        Vec3 forward_unit,
        Vec3 up_unit);
    EngineResult (*submit_samples)(
        void *backend_state,
        const float *interleaved_samples,
        uint32_t sample_frame_count);
} AudioBackendVTable;

typedef struct AudioBackend {
    const AudioBackendVTable *vtable;
    void *backend_state;
} AudioBackend;

#endif
```
