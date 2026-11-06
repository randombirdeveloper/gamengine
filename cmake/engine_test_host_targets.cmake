target_sources(engine_test_runner PRIVATE
    tests/test_suites_host.h
    tests/test_suites_host.c
    tests/host/test_host_log_defs.h
    tests/host/test_host_log.h
    tests/host/test_host_log.c
    tests/host/test_engine_host_defs.h
    tests/host/test_engine_host.h
    tests/host/test_engine_host.c
    tests/host/test_host_scene_defs.h
    tests/host/test_host_scene.h
    tests/host/test_host_scene.c
    tests/host/test_host_entity_defs.h
    tests/host/test_host_entity.h
    tests/host/test_host_entity.c
    tests/host/test_host_history_defs.h
    tests/host/test_host_history.h
    tests/host/test_host_history.c
    tests/host/test_host_reflect_defs.h
    tests/host/test_host_reflect.h
    tests/host/test_host_reflect.c
    tests/host/test_host_viewport_defs.h
    tests/host/test_host_viewport.h
    tests/host/test_host_viewport.c
    tests/host/test_host_play_defs.h
    tests/host/test_host_play.h
    tests/host/test_host_play.c
    tests/host/test_host_internal_defs.h
    tests/host/test_host_internal.h
    tests/host/test_host_internal.c
)

target_link_libraries(engine_test_runner PRIVATE
    engine_host
)
