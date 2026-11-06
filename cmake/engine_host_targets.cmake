add_library(engine_host STATIC
    src/host/host_defs.h
    src/host/host_log.h
    src/host/host_log.c
    src/host/host_internal.h
    src/host/host_internal.c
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

add_dependencies(engine_host compliance_audit)

target_link_libraries(engine_host
    PUBLIC
        engine_editor
        engine_orchestration
        engine_platform_input_audio
        engine_scene
        engine_ecs
        engine_math
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)
