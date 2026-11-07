target_sources(engine_test_runner PRIVATE
    tests/test_suites_project.h
    tests/test_suites_project.c
    tests/project/test_project_manifest_defs.h
    tests/project/test_project_manifest.h
    tests/project/test_project_manifest.c
    tests/project/test_project_manifest_json_defs.h
    tests/project/test_project_manifest_json.h
    tests/project/test_project_manifest_json.c
    tests/project/test_project_manifest_json_reader_defs.h
    tests/project/test_project_manifest_json_reader.h
    tests/project/test_project_manifest_json_reader.c
    tests/project/test_project_manifest_json_writer_defs.h
    tests/project/test_project_manifest_json_writer.h
    tests/project/test_project_manifest_json_writer.c
    tests/project/test_project_manager_defs.h
    tests/project/test_project_manager.h
    tests/project/test_project_manager.c
    tests/core/test_job_system_defs.h
    tests/core/test_job_system.h
    tests/core/test_job_system.c
)

target_link_libraries(engine_test_runner PRIVATE
    engine_project
)
