add_library(engine SHARED
    src/core/engine_app.c
    src/core/engine_app_state_types.h
    src/core/engine_app_scene.h
    src/core/engine_app_scene.c
    src/core/engine_app.h
    src/core/engine_app_pacer.c
    src/core/engine_app_pacer.h
    src/core/game_module.c
    src/core/game_module.h
    src/host/host_defs.h
    src/host/host_log.h
    src/host/host_log.c
    src/host/engine_host.h
    src/host/engine_host.c
    src/host/host_scene.h
    src/host/host_scene.c
    src/host/host_entity.h
    src/host/host_entity.c
    src/host/host_history.h
    src/host/host_history.c
    src/host/host_reflect.h
    src/host/host_reflect.c
    src/host/host_viewport.h
    src/host/host_viewport.c
    src/host/host_play.h
    src/host/host_play.c
)

add_dependencies(engine compliance_audit)

target_compile_definitions(engine PRIVATE ENGINE_BUILD_DLL=1)

target_include_directories(engine
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(engine
    PUBLIC
        engine_game
        engine_editor
        engine_orchestration
        engine_passes_2d
        engine_passes_3d
        engine_renderer_core
        engine_backend_sdl_gpu
        engine_debug
        engine_physics_3d
        engine_physics_2d
        engine_physics_common
        engine_assets
        engine_scene
        engine_ecs
        engine_math
        engine_backend_sdl3
        engine_platform_input_audio
        engine_data
        engine_foundation
        engine_blueprint
        engine_script
        engine_gameplay
        engine_project
    PRIVATE
        engine_strict_c17_flags
)

if(MINGW)
    target_link_options(engine PRIVATE -static-libgcc)
endif()
set_target_properties(engine PROPERTIES
    OUTPUT_NAME "engine"
    PREFIX ""
)

if(WIN32 AND TARGET SDL3::SDL3-shared)
    add_custom_command(TARGET engine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared>
            $<TARGET_FILE_DIR:engine>
    )
endif()
