add_library(engine_project STATIC
    src/project/project_defs.h
    src/project/project_manifest.h
    src/project/project_manifest.c
    src/project/project_manifest_json.h
    src/project/project_manifest_json.c
    src/project/project_manifest_json_reader.h
    src/project/project_manifest_json_reader.c
    src/project/project_manifest_json_writer.h
    src/project/project_manifest_json_writer.c
    src/project/project_manager.h
    src/project/project_manager.c
)

add_dependencies(engine_project compliance_audit)

target_link_libraries(engine_project
    PUBLIC
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)
