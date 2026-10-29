target_sources(engine_test_runner PRIVATE
    tests/renderer/rhi/test_rhi_types_defs.h
    tests/renderer/rhi/test_rhi_types.h
    tests/renderer/rhi/test_rhi_types.c
    tests/renderer/rhi/test_rhi_cmd_list_defs.h
    tests/renderer/rhi/test_rhi_cmd_list.h
    tests/renderer/rhi/test_rhi_cmd_list.c
    tests/renderer/rhi/test_rhi_device_defs.h
    tests/renderer/rhi/test_rhi_device.h
    tests/renderer/rhi/test_rhi_device.c
)

target_link_libraries(engine_test_runner
    PRIVATE
        engine_rhi
)
