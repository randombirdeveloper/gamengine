# Engineering Standard 02: CMake + Ninja + SDL3 Build Blueprint

## 1. Locked Ninja Presets (`CMakePresets.json`)

Every build configuration locks `"generator": "Ninja"` and enforces ISO C17 without compiler extensions:

```json
{
  "version": 6,
  "cmakeMinimumRequired": {
    "major": 3,
    "minor": 26,
    "patch": 0
  },
  "configurePresets": [
    {
      "name": "ninja-base",
      "hidden": true,
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/build/${presetName}",
      "cacheVariables": {
        "CMAKE_C_STANDARD": "17",
        "CMAKE_C_STANDARD_REQUIRED": "ON",
        "CMAKE_C_EXTENSIONS": "OFF",
        "CMAKE_EXPORT_COMPILE_COMMANDS": "ON"
      }
    },
    {
      "name": "ninja-debug",
      "inherits": "ninja-base",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "ENGINE_ENABLE_SANITIZERS": "OFF"
      }
    },
    {
      "name": "ninja-asan-ubsan",
      "inherits": "ninja-base",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "ENGINE_ENABLE_SANITIZERS": "ON"
      }
    },
    {
      "name": "ninja-headless-ci",
      "inherits": "ninja-base",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "RelWithDebInfo",
        "ENGINE_FORCE_HEADLESS_TESTS": "ON"
      }
    },
    {
      "name": "ninja-release",
      "inherits": "ninja-base",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Release",
        "CMAKE_INTERPROCEDURAL_OPTIMIZATION": "ON"
      }
    }
  ]
}
```

---

## 2. Generator Guard & Strict Warning Flags (`cmake/compiler_warnings.cmake`)

`CMakeLists.txt` rejects any non-Ninja invocation at configure time and attaches fatal warning flags through an interface target `engine_strict_c17_flags` (remember: zero `#` comments inside `.cmake` or `CMakeLists.txt` files!):

```cmake
if(NOT CMAKE_GENERATOR STREQUAL "Ninja")
    message(FATAL_ERROR "Constitutional build rule violation: Ninja generator (-G Ninja) is mandatory.")
endif()

add_library(engine_strict_c17_flags INTERFACE)

if(MSVC)
    target_compile_options(engine_strict_c17_flags INTERFACE
        /W4
        /WX
        /permissive-
        /std:c17
        /we4244
        /we4267
        /we4456
        /we4701
    )
else()
    target_compile_options(engine_strict_c17_flags INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -Wconversion
        -Wsign-conversion
        -Wshadow
        -Wstrict-prototypes
        -Wmissing-prototypes
        -Wundef
        -Wvla
        -Wdouble-promotion
        -Wformat=2
        -fno-common
    )
endif()
```

---

## 3. Mandatory Pre-Build Compliance Target (`cmake/compliance_gate.cmake`)

Every domain library depends on `compliance_audit` so `ninja` automatically rejects any build containing comments, `> 300`-line files, unpaired headers, magic literals, or missing tests:

```cmake
find_program(POWERSHELL_EXECUTABLE NAMES pwsh powershell REQUIRED)

add_custom_target(compliance_audit ALL
    COMMAND ${POWERSHELL_EXECUTABLE}
        -NoProfile
        -NonInteractive
        -ExecutionPolicy Bypass
        -File "${CMAKE_SOURCE_DIR}/.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1"
        -WorkspaceRoot "${CMAKE_SOURCE_DIR}"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    VERBATIM
)
```

---

## 4. Isolating `SDL3::SDL3` Strictly to `engine_backend_sdl3`

To guarantee at compile time that `<SDL3/SDL.h>` cannot leak into `core`, `math`, `ecs`, `vfs`, `config`, `i18n`, `physics`, or `passes_2d`:

```cmake
add_library(engine_backend_sdl3 STATIC
    src/platform/backend_sdl3/sdl3_platform_backend.h
    src/platform/backend_sdl3/sdl3_platform_backend.c
    src/platform/backend_sdl3/sdl3_event_translator.h
    src/platform/backend_sdl3/sdl3_event_translator.c
    src/renderer/backend_sdl_gpu/sdl_gpu_device.h
    src/renderer/backend_sdl_gpu/sdl_gpu_device.c
    src/renderer/backend_sdl_gpu/sdl_gpu_resources.h
    src/renderer/backend_sdl_gpu/sdl_gpu_resources.c
    src/renderer/backend_sdl_gpu/sdl_gpu_pipeline.h
    src/renderer/backend_sdl_gpu/sdl_gpu_pipeline.c
    src/renderer/backend_sdl_gpu/sdl_gpu_swapchain.h
    src/renderer/backend_sdl_gpu/sdl_gpu_swapchain.c
    src/audio/backend_sdl3/sdl3_audio_backend.h
    src/audio/backend_sdl3/sdl3_audio_backend.c
)

add_dependencies(engine_backend_sdl3 compliance_audit)

target_include_directories(engine_backend_sdl3 PUBLIC "${CMAKE_SOURCE_DIR}/src")

target_link_libraries(engine_backend_sdl3
    PUBLIC
        engine_foundation
        engine_rhi_interface
    PRIVATE
        engine_strict_c17_flags
        SDL3::SDL3
)
```

Notice `SDL3::SDL3` is linked **`PRIVATE`**! Downstream targets linking against `engine_rhi_interface` or `engine_systems_2d` do not even receive SDL3's include directory in their compiler flags—making SDL3 header leakage physically impossible to compile!
