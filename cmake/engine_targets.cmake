add_library(engine_foundation STATIC
    src/core/compiler_attributes.h
    src/core/core_defs.h
    src/core/engine_result_defs.h
    src/core/engine_result.h
    src/core/engine_result.c
    src/core/string_view_defs.h
    src/core/string_view.h
    src/core/string_view.c
    src/core/hash_fnv1a_defs.h
    src/core/hash_fnv1a.h
    src/core/hash_fnv1a.c
    src/memory/memory_defs.h
    src/memory/allocator.h
    src/memory/allocator.c
    src/memory/os_memory_backend.h
    src/memory/os_memory_backend.c
    src/memory/tracking_allocator.h
    src/memory/tracking_allocator.c
    src/memory/failing_allocator.h
    src/memory/failing_allocator.c
    src/memory/linear_arena.h
    src/memory/linear_arena.c
    src/memory/frame_arena.h
    src/memory/frame_arena.c
    src/memory/pool_allocator.h
    src/memory/pool_allocator.c
    src/memory/freelist_allocator.h
    src/memory/freelist_allocator.c
    src/containers/handle_defs.h
    src/containers/handle.h
    src/containers/handle.c
    src/containers/dense_array_defs.h
    src/containers/dense_array.h
    src/containers/dense_array.c
    src/containers/slot_map_defs.h
    src/containers/slot_map.h
    src/containers/slot_map.c
    src/containers/hash_table_defs.h
    src/containers/hash_table.h
    src/containers/hash_table.c
    src/containers/string_intern_defs.h
    src/containers/string_intern.h
    src/containers/string_intern.c
    src/containers/ring_buffer_defs.h
    src/containers/ring_buffer.h
    src/containers/ring_buffer.c
)

add_dependencies(engine_foundation compliance_audit)

target_include_directories(engine_foundation
    PUBLIC
        "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_backend_sdl3 INTERFACE)
target_link_libraries(engine_backend_sdl3
    INTERFACE
        SDL3::SDL3
)

add_executable(engine_test_runner
    tests/test_main.c
    tests/framework/test_defs.h
    tests/framework/test_runner.h
    tests/framework/test_runner.c
    tests/framework/test_assertions.h
    tests/framework/test_assertions.c
    tests/fixtures/fixture_memory_defs.h
    tests/fixtures/fixture_memory.h
    tests/fixtures/fixture_memory.c
    tests/core/test_engine_result_defs.h
    tests/core/test_engine_result.h
    tests/core/test_engine_result.c
    tests/core/test_string_view_defs.h
    tests/core/test_string_view.h
    tests/core/test_string_view.c
    tests/core/test_hash_fnv1a_defs.h
    tests/core/test_hash_fnv1a.h
    tests/core/test_hash_fnv1a.c
    tests/memory/test_allocator_defs.h
    tests/memory/test_allocator.h
    tests/memory/test_allocator.c
    tests/memory/test_os_memory_backend_defs.h
    tests/memory/test_os_memory_backend.h
    tests/memory/test_os_memory_backend.c
    tests/memory/test_tracking_allocator_defs.h
    tests/memory/test_tracking_allocator.h
    tests/memory/test_tracking_allocator.c
    tests/memory/test_failing_allocator_defs.h
    tests/memory/test_failing_allocator.h
    tests/memory/test_failing_allocator.c
    tests/memory/test_linear_arena_defs.h
    tests/memory/test_linear_arena.h
    tests/memory/test_linear_arena.c
    tests/memory/test_frame_arena_defs.h
    tests/memory/test_frame_arena.h
    tests/memory/test_frame_arena.c
    tests/memory/test_pool_allocator_defs.h
    tests/memory/test_pool_allocator.h
    tests/memory/test_pool_allocator.c
    tests/memory/test_freelist_allocator_defs.h
    tests/memory/test_freelist_allocator.h
    tests/memory/test_freelist_allocator.c
    tests/containers/test_handle_defs.h
    tests/containers/test_handle.h
    tests/containers/test_handle.c
    tests/containers/test_dense_array_defs.h
    tests/containers/test_dense_array.h
    tests/containers/test_dense_array.c
    tests/containers/test_slot_map_defs.h
    tests/containers/test_slot_map.h
    tests/containers/test_slot_map.c
    tests/containers/test_hash_table_defs.h
    tests/containers/test_hash_table.h
    tests/containers/test_hash_table.c
    tests/containers/test_string_intern_defs.h
    tests/containers/test_string_intern.h
    tests/containers/test_string_intern.c
    tests/containers/test_ring_buffer_defs.h
    tests/containers/test_ring_buffer.h
    tests/containers/test_ring_buffer.c
)

add_dependencies(engine_test_runner compliance_audit)

target_include_directories(engine_test_runner
    PRIVATE
        "${CMAKE_SOURCE_DIR}/tests"
)

target_link_libraries(engine_test_runner
    PRIVATE
        engine_foundation
        engine_strict_c17_flags
)

add_test(
    NAME engine_unit_tests
    COMMAND engine_test_runner
)
