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
    tests/editor/test_editor_camera_defs.h
    tests/editor/test_editor_camera.h
    tests/editor/test_editor_camera.c
    tests/editor/test_editor_gizmo_defs.h
    tests/editor/test_editor_gizmo.h
    tests/editor/test_editor_gizmo.c
    tests/editor/test_editor_picker_defs.h
    tests/editor/test_editor_picker.h
    tests/editor/test_editor_picker.c
    tests/editor/test_editor_grid_defs.h
    tests/editor/test_editor_grid.h
    tests/editor/test_editor_grid.c
    tests/editor/test_editor_panel_hierarchy_defs.h
    tests/editor/test_editor_panel_hierarchy.h
    tests/editor/test_editor_panel_hierarchy.c
    tests/editor/test_editor_panel_inspector_defs.h
    tests/editor/test_editor_panel_inspector.h
    tests/editor/test_editor_panel_inspector.c
)

target_link_libraries(engine_test_runner PRIVATE
    engine_editor
)
