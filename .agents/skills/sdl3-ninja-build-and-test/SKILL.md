---
name: sdl3-ninja-build-and-test
description: >-
  Complete operational workflow for configuring CMake with Ninja presets, linking SDL3
  exclusively to hardware backends, compiling with zero warnings (-Werror), and running
  headless unit, integration, OOM-sweep, and ASan/UBSan test suites.
---

# SDL3 + Ninja Build and Test Skill

Activate this skill whenever configuring the build system, adding targets to CMake, compiling SDL3 backends, diagnosing compiler warnings, or executing automated tests.

---

## 1. Mandatory Build Toolchain Rules

1. **Ninja Only**: Every CMake configure step **MUST** use a Ninja preset (`-G Ninja`). Never invoke MSBuild, Visual Studio generators, NMake, or Unix Makefiles.
2. **Warnings Are Fatal Errors**: All targets compile under strict ISO C17 with `-Werror` (Clang/GCC) or `/WX` (MSVC). Do not suppress warnings with `#pragma` unless wrapping external vendor headers inside isolated SDL3 backend translation units.
3. **Explicit File Lists**: List every `.c` and `.h` file explicitly in `CMakeLists.txt` / `cmake/*.cmake`. Never use `file(GLOB ...)`.

---

## 2. Standard Command Sequences

### Step 1: Configure Ninja Build Tree

```powershell
cmake --preset ninja-debug
```

For AddressSanitizer + UndefinedBehaviorSanitizer verification:

```powershell
cmake --preset ninja-asan-ubsan
```

### Step 2: Run Structural Compliance Gate & Compile via Ninja

```powershell
ninja -C build/ninja-debug
```

*(Note: `ninja` automatically runs the `compliance_audit` target first, followed by incremental compilation of all engine static libraries, `engine_runtime`, and `engine_test_runner`.)*

### Step 3: Execute Complete Headless Test Suite

```powershell
ctest --test-dir build/ninja-debug --output-on-failure
```

To execute a targeted domain suite during rapid iteration before running the full suite:

```powershell
./build/ninja-debug/engine_test_runner --suite input_action_map
```

---

## 3. SDL3 API Migration & Backend Guardrails

When writing code inside `src/platform/backend_sdl3/`, `src/renderer/backend_sdl_gpu/`, or `src/audio/backend_sdl3/`:

1. **Include Paths**: Always use `#include <SDL3/SDL.h>` and `#include <SDL3/SDL_gpu.h>`. Never reference SDL2 headers.
2. **SDL3 Boolean Return Convention**: In SDL3, initialization and setter functions (`SDL_InitSubSystem`, `SDL_SetWindowTitle`, `SDL_PutAudioStreamData`, `SDL_UploadToGPUBuffer`) return `bool` (`true` on success, `false` on failure)—**NOT** `0` / `-1` like SDL2! Always check `if (!SDL_Function(...))` and translate failures immediately into `ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE` or `ENGINE_RESULT_ERR_RHI_DEVICE_FAILURE`.
3. **Zero SDL3 Leakage**: Never expose `SDL_Window *`, `SDL_GPUDevice *`, `SDL_GPUTexture *`, or `SDL_AudioStream *` in any header outside the four `backend_sdl*` directories. Keep them inside private backend state structs cast from `void *backend_state`.
4. **Headless Parity**: Every new VTable method added to `PlatformWindow`, `RhiDevice`, or `AudioBackend` **MUST** simultaneously be implemented in `backend_mock*` and covered by headless unit tests.
