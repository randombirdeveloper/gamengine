add_library(engine SHARED
    src/core/engine_app.c
    src/core/engine_app_state_types.h
    src/core/engine_app_scene.h
    src/core/engine_app_scene.c
    src/core/engine_app.h
)

add_dependencies(engine compliance_audit)

target_compile_definitions(engine PRIVATE ENGINE_BUILD_DLL=1)

target_include_directories(engine
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(engine
    PRIVATE
        "$<LINK_LIBRARY:WHOLE_ARCHIVE,engine_editor,engine_orchestration,engine_passes_2d,engine_passes_3d,engine_renderer_core,engine_backend_sdl_gpu,engine_backend_mock_rhi,engine_debug,engine_physics_3d,engine_physics_2d,engine_physics_common,engine_assets,engine_scene,engine_ecs,engine_math,engine_backend_sdl3,engine_platform_input_audio,engine_data,engine_foundation,engine_blueprint,engine_script,engine_gameplay,engine_project,engine_sw3d,engine_rhi,engine_ui,engine_render_extract,engine_physics_bridge,engine_animation,engine_host>"
        engine_strict_c17_flags
)

if(MINGW)
    target_link_options(engine PRIVATE -static-libgcc -Wl,--export-all-symbols)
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
