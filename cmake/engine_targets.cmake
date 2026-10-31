add_library(engine_foundation STATIC
    src/core/compiler_attributes.h
    src/core/engine_export_defs.h
    src/core/core_defs.h
    src/core/game_module_defs.h
    src/core/game_module.h
    src/core/game_module.c
    src/core/engine_result_defs.h
    src/core/engine_result.h
    src/core/engine_result.c
    src/core/string_view_defs.h
    src/core/string_view.h
    src/core/string_view.c
    src/core/hash_fnv1a_defs.h
    src/core/hash_fnv1a.h
    src/core/hash_fnv1a.c
    src/core/clock_defs.h
    src/core/clock_source.h
    src/core/clock_source.c
    src/core/time_accumulator.h
    src/core/time_accumulator.c
    src/memory/memory_defs.h
    src/memory/allocator.h
    src/memory/allocator.c
    src/memory/os_memory_backend.h
    src/memory/os_memory_backend.c
    src/memory/tracking_allocator.h
    src/memory/tracking_allocator.c
    src/memory/failing_allocator.h
    src/memory/failing_allocator.c
    src/memory/linear_arena.h
    src/memory/linear_arena.c
    src/memory/frame_arena.h
    src/memory/frame_arena.c
    src/memory/pool_allocator.h
    src/memory/pool_allocator.c
    src/memory/freelist_allocator.h
    src/memory/freelist_allocator.c
    src/containers/handle_defs.h
    src/containers/handle.h
    src/containers/handle.c
    src/containers/dense_array_defs.h
    src/containers/dense_array.h
    src/containers/dense_array.c
    src/containers/slot_map_defs.h
    src/containers/slot_map.h
    src/containers/slot_map.c
    src/containers/hash_table_defs.h
    src/containers/hash_table.h
    src/containers/hash_table.c
    src/containers/string_intern_defs.h
    src/containers/string_intern.h
    src/containers/string_intern.c
    src/containers/ring_buffer_defs.h
    src/containers/ring_buffer.h
    src/containers/ring_buffer.c
)

add_dependencies(engine_foundation compliance_audit)

target_include_directories(engine_foundation
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_data STATIC
    src/vfs/vfs_defs.h
    src/vfs/vfs_path.h
    src/vfs/vfs_path.c
    src/vfs/vfs_backend.h
    src/vfs/vfs_backend.c
    src/vfs/vfs_context.h
    src/vfs/vfs_context.c
    src/vfs/vfs_backend_mock.h
    src/vfs/vfs_backend_mock.c
    src/vfs/vfs_backend_os.h
    src/vfs/vfs_backend_os.c
    src/vfs/vfs_archive_format.h
    src/vfs/vfs_archive_format.c
    src/vfs/vfs_backend_archive.h
    src/vfs/vfs_backend_archive.c
    src/config/config_defs.h
    src/config/config_types.h
    src/config/config_lexer.h
    src/config/config_lexer.c
    src/config/config_number.h
    src/config/config_number.c
    src/config/config_store.h
    src/config/config_store.c
    src/config/config_parser.h
    src/config/config_parser.c
    src/config/config_schema.h
    src/config/config_schema.c
    src/config/config_watcher.h
    src/config/config_watcher.c
    src/i18n/i18n_defs.h
    src/i18n/i18n_utf8.h
    src/i18n/i18n_utf8.c
    src/i18n/i18n_plural.h
    src/i18n/i18n_plural.c
    src/i18n/i18n_formatter.h
    src/i18n/i18n_formatter.c
    src/i18n/i18n_catalog.h
    src/i18n/i18n_catalog.c
    src/i18n/i18n_manifest.h
    src/i18n/i18n_manifest.c
    src/i18n/i18n_context.h
    src/i18n/i18n_context.c
    src/log/log_defs.h
    src/log/log_context.h
    src/log/log_context.c
    src/log/log_sink_memory.h
    src/log/log_sink_memory.c
    src/log/log_sink_vfs.h
    src/log/log_sink_vfs.c
)

add_dependencies(engine_data compliance_audit)

target_link_libraries(engine_data
    PUBLIC
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_debug STATIC
    src/debug/debug_defs.h
    src/debug/telemetry_tracker.h
    src/debug/telemetry_tracker.c
    src/debug/profiler_overlay.h
    src/debug/profiler_overlay.c
    src/debug/replay_recorder.h
    src/debug/replay_recorder.c
    src/debug/replay_player.h
    src/debug/replay_player.c
    src/debug/in_game_console_defs.h
    src/debug/in_game_console.h
    src/debug/in_game_console.c
)

add_dependencies(engine_debug compliance_audit)

target_link_libraries(engine_debug
    PUBLIC
        engine_platform_input_audio
        engine_ui
        engine_data
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_platform_input_audio STATIC
    src/platform/platform_defs.h
    src/platform/platform_scancode_defs.h
    src/platform/platform_events.h
    src/platform/platform_events.c
    src/platform/platform_window.h
    src/platform/platform_window.c
    src/platform/backend_mock/mock_platform_backend.h
    src/platform/backend_mock/mock_platform_backend.c
    src/input/input_defs.h
    src/input/input_device_state.h
    src/input/input_device_state.c
    src/input/input_action_map.h
    src/input/input_action_map.c
    src/input/input_binding_loader.h
    src/input/input_binding_loader.c
    src/input/input_manager.h
    src/input/input_manager.c
    src/audio/audio_defs.h
    src/audio/audio_backend.h
    src/audio/audio_backend.c
    src/audio/backend_mock/mock_audio_backend.h
    src/audio/backend_mock/mock_audio_backend.c
    src/audio/audio_mixer.h
    src/audio/audio_mixer.c
    src/audio/audio_spatial3d.h
    src/audio/audio_spatial3d.c
    src/audio/audio_engine.h
    src/audio/audio_engine.c
)

add_dependencies(engine_platform_input_audio compliance_audit)

target_link_libraries(engine_platform_input_audio
    PUBLIC
        engine_data
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_backend_sdl3 STATIC
    src/platform/backend_sdl3/sdl3_event_translator.h
    src/platform/backend_sdl3/sdl3_event_translator.c
    src/platform/backend_sdl3/sdl3_platform_backend.h
    src/platform/backend_sdl3/sdl3_platform_backend.c
    src/audio/backend_sdl3/sdl3_audio_backend.h
    src/audio/backend_sdl3/sdl3_audio_backend.c
)

add_dependencies(engine_backend_sdl3 compliance_audit)

target_link_libraries(engine_backend_sdl3
    PUBLIC
        engine_platform_input_audio
        SDL3::SDL3
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_orchestration STATIC
    src/core/engine_bootstrap_defs.h
    src/core/engine_bootstrap.h
    src/core/engine_bootstrap.c
    src/core/engine_subsystems_defs.h
    src/core/engine_subsystems.h
    src/core/engine_subsystems.c
)

add_dependencies(engine_orchestration compliance_audit)

target_link_libraries(engine_orchestration
    PUBLIC
        engine_render_extract
        engine_physics_bridge
        engine_passes_2d
        engine_passes_3d
        engine_renderer_core
        engine_physics_3d
        engine_physics_2d
        engine_physics_common
        engine_assets
        engine_scene
        engine_ecs
        engine_math
        engine_platform_input_audio
        engine_data
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_executable(engine_app WIN32
    src/main.c
    src/core/engine_app_defs.h
    src/core/engine_app.h
    src/core/engine_app.c
    src/core/engine_app_pacer_defs.h
    src/core/engine_app_pacer.h
    src/core/engine_app_pacer.c
)

if(WIN32)
    target_link_options(engine_app PRIVATE -mwindows)
endif()

add_dependencies(engine_app compliance_audit)

target_link_libraries(engine_app
    PRIVATE
        engine_editor
        engine_game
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
        engine_strict_c17_flags
)

if(WIN32 AND TARGET SDL3::SDL3-shared)
    add_custom_command(TARGET engine_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared>
            $<TARGET_FILE_DIR:engine_app>
    )
endif()
