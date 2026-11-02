cmake_minimum_required(VERSION 3.26)

project(gamengine
    VERSION 0.1.0
    LANGUAGES C
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENGINE_ENABLE_SANITIZERS "Enable ASan and UBSan instrumentation" OFF)
option(ENGINE_FORCE_HEADLESS_TESTS "Force headless mock backends in automated tests" ON)
option(ENGINE_REQUIRE_SHADERS "Require SPIR-V shader compilation" OFF)

enable_testing()

include("${CMAKE_SOURCE_DIR}/cmake/compiler_warnings.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/compliance_gate.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/sdl3_dependency.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/shader_compiler.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_world_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_renderer_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_world_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_renderer_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_game_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_game_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_editor_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_editor_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_blueprint_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_blueprint_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_script_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_script_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_gameplay_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_gameplay_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_project_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_project_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_host_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_test_host_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_dll_targets.cmake")
include("${CMAKE_SOURCE_DIR}/cmake/engine_fps_shaders.cmake")
