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
    src/input/input_binding_state.h
    src/input/input_binding_state.c
    src/input/input_binding_prompt.h
    src/input/input_binding_prompt.c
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
    src/audio/audio_clip_convert.h
    src/audio/audio_clip_convert.c
)

add_dependencies(engine_platform_input_audio compliance_audit)

target_link_libraries(engine_platform_input_audio
    PUBLIC
        engine_data
    PRIVATE
        engine_strict_c17_flags
)
