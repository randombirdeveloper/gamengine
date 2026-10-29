target_sources(engine_test_runner PRIVATE
    tests/test_suites_script.h
    tests/test_suites_script.c
    tests/script/test_script_context_defs.h
    tests/script/test_script_context.h
    tests/script/test_script_context.c
    tests/script/test_script_bindings_defs.h
    tests/script/test_script_bindings.h
    tests/script/test_script_bindings.c
)

target_link_libraries(engine_test_runner PRIVATE
    engine_script
)
