add_library(engine_editor STATIC
    src/editor/editor_defs.h
    src/editor/editor_context.h
    src/editor/editor_context.c
    src/editor/editor_history.h
    src/editor/editor_history.c
    src/editor/editor_dockspace.h
    src/editor/editor_dockspace.c
    src/editor/editor_camera.h
    src/editor/editor_camera.c
    src/editor/editor_gizmo.h
    src/editor/editor_gizmo.c
    src/editor/editor_picker.h
    src/editor/editor_picker.c
    src/editor/editor_grid.h
    src/editor/editor_grid.c
    src/editor/editor_panel_hierarchy.h
    src/editor/editor_panel_hierarchy.c
    src/editor/editor_panel_inspector.h
    src/editor/editor_panel_inspector.c
    src/editor/editor_panel_assets.h
    src/editor/editor_panel_assets.c
    src/editor/editor_panel_console.h
    src/editor/editor_panel_console.c
)

add_dependencies(engine_editor compliance_audit)

target_link_libraries(engine_editor
    PUBLIC
        engine_foundation
        engine_math
        engine_ui
    PRIVATE
        engine_strict_c17_flags
)
