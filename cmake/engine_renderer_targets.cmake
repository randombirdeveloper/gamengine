add_library(engine_rhi STATIC
    src/renderer/rhi/rhi_defs.h
    src/renderer/rhi/rhi_types.h
    src/renderer/rhi/rhi_types.c
    src/renderer/rhi/rhi_cmd_list.h
    src/renderer/rhi/rhi_cmd_list.c
    src/renderer/rhi/rhi_device.h
    src/renderer/rhi/rhi_device.c
)

add_dependencies(engine_rhi compliance_audit)

target_link_libraries(engine_rhi
    PUBLIC
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_backend_mock_rhi STATIC
    src/renderer/backend_mock_rhi/mock_rhi_defs.h
    src/renderer/backend_mock_rhi/mock_rhi_resources.h
    src/renderer/backend_mock_rhi/mock_rhi_resources.c
    src/renderer/backend_mock_rhi/mock_rhi_recorder.h
    src/renderer/backend_mock_rhi/mock_rhi_recorder.c
    src/renderer/backend_mock_rhi/mock_rhi_device.h
    src/renderer/backend_mock_rhi/mock_rhi_device.c
)

add_dependencies(engine_backend_mock_rhi compliance_audit)

target_link_libraries(engine_backend_mock_rhi
    PUBLIC
        engine_rhi
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)
