add_library(engine_editor STATIC
    src/editor/editor_defs.h
    src/editor/editor_context.h
    src/editor/editor_context.c
    src/editor/editor_history.h
    src/editor/editor_history.c
    src/editor/editor_dockspace.h
    src/editor/editor_dockspace.c
)

add_dependencies(engine_editor compliance_audit)

target_link_libraries(engine_editor
    PUBLIC
        engine_foundation
        engine_ui
    PRIVATE
        engine_strict_c17_flags
)
