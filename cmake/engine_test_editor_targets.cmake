target_sources(engine_test_runner PRIVATE
    tests/test_suites_editor.h
    tests/test_suites_editor.c
    tests/editor/test_editor_context_defs.h
    tests/editor/test_editor_context.h
    tests/editor/test_editor_context.c
    tests/editor/test_editor_history_defs.h
    tests/editor/test_editor_history.h
    tests/editor/test_editor_history.c
    tests/editor/test_editor_dockspace_defs.h
    tests/editor/test_editor_dockspace.h
    tests/editor/test_editor_dockspace.c
)

target_link_libraries(engine_test_runner PRIVATE
    engine_editor
)
