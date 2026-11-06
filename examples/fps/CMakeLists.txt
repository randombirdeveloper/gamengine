add_library(example_fps SHARED)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/engine_fps_runtime_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/engine_fps_combat_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/engine_fps_world_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/engine_fps_view_sources.cmake")

add_dependencies(example_fps compliance_audit example_isolation_audit)

target_compile_definitions(example_fps PRIVATE ENGINE_BUILD_DYNAMIC_GAME_MODULE=1)

set_target_properties(example_fps PROPERTIES
    OUTPUT_NAME "example_fps"
    PREFIX ""
)

target_include_directories(example_fps
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(example_fps
    PUBLIC
        engine
    PRIVATE
        engine_strict_c17_flags
)

if(MINGW)
    target_link_options(example_fps PRIVATE -static-libgcc -Wl,--export-all-symbols)
endif()

find_program(FPS_GLSLANG_EXECUTABLE NAMES glslang glslangValidator
    HINTS "${CMAKE_SOURCE_DIR}/build/tools/glslang/bin")
if(FPS_GLSLANG_EXECUTABLE)
    set(FPS_SHADER_OUTPUTS "")
    foreach(SHADER fps_mesh fps_decal fps_hud fps_skinned)
      foreach(STAGE vert frag)
        set(FPS_SHADER_SOURCE "${CMAKE_SOURCE_DIR}/data/shaders/${SHADER}.${STAGE}.glsl")
        set(FPS_SHADER_OUTPUT "${CMAKE_SOURCE_DIR}/data/shaders/spirv/${SHADER}.${STAGE}.spv")
        add_custom_command(OUTPUT "${FPS_SHADER_OUTPUT}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_SOURCE_DIR}/data/shaders/spirv"
            COMMAND "${FPS_GLSLANG_EXECUTABLE}" -V -S ${STAGE} "${FPS_SHADER_SOURCE}" -o "${FPS_SHADER_OUTPUT}"
            DEPENDS "${FPS_SHADER_SOURCE}" VERBATIM)
        list(APPEND FPS_SHADER_OUTPUTS "${FPS_SHADER_OUTPUT}")
      endforeach()
    endforeach()
    add_custom_target(example_fps_shaders ALL DEPENDS ${FPS_SHADER_OUTPUTS})
    add_dependencies(example_fps example_fps_shaders)
endif()

add_executable(example_fps_test_runner
    tests/test_fps_main.c
    ${CMAKE_SOURCE_DIR}/tests/framework/test_runner.c
    ${CMAKE_SOURCE_DIR}/tests/framework/test_assertions.c
    ${CMAKE_SOURCE_DIR}/tests/framework/test_sanitizer_probe.c
    ${CMAKE_SOURCE_DIR}/tests/fixtures/fixture_memory.c
    ${CMAKE_SOURCE_DIR}/tests/fixtures/fixture_vfs_config.c
)

include("${CMAKE_CURRENT_LIST_DIR}/cmake/engine_test_fps_runtime_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/engine_test_fps_combat_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/engine_test_fps_world_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/engine_test_fps_view_sources.cmake")

target_include_directories(example_fps_test_runner
    PRIVATE
        "${CMAKE_SOURCE_DIR}/tests"
        "${CMAKE_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests"
)

target_compile_definitions(example_fps_test_runner PRIVATE ENGINE_TEST_RUNNER=1)

target_link_libraries(example_fps_test_runner
    PRIVATE
        example_fps
        engine
        engine_strict_c17_flags
)

if(WIN32)
    add_custom_command(TARGET example_fps_test_runner POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:engine>
            $<TARGET_FILE_DIR:example_fps_test_runner>
    )
    if(TARGET SDL3::SDL3-shared)
        add_custom_command(TARGET example_fps_test_runner POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3-shared>
                $<TARGET_FILE_DIR:example_fps_test_runner>
        )
    endif()
endif()

add_test(
    NAME example_fps_unit_tests
    COMMAND example_fps_test_runner
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

set_tests_properties(example_fps_unit_tests PROPERTIES
    ENVIRONMENT "PATH=$<TARGET_FILE_DIR:engine>\;$ENV{PATH}"
)
