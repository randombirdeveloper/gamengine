add_library(engine_debug STATIC
    src/debug/frame_snapshot.h
    src/debug/frame_snapshot.c
    src/debug/frame_snapshot_defs.h
    src/debug/frame_telemetry_defs.h
    src/debug/frame_telemetry.h
    src/debug/frame_telemetry.c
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
