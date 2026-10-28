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

add_library(engine_data STATIC
    src/vfs/vfs_defs.h
    src/vfs/vfs_path.h
    src/vfs/vfs_path.c
    src/vfs/vfs_backend.h
    src/vfs/vfs_backend.c
    src/vfs/vfs_context.h
    src/vfs/vfs_context.c
    src/vfs/vfs_backend_mock.h
    src/vfs/vfs_backend_mock.c
    src/vfs/vfs_backend_os.h
    src/vfs/vfs_backend_os.c
    src/vfs/vfs_archive_format.h
    src/vfs/vfs_archive_format.c
    src/vfs/vfs_backend_archive.h
    src/vfs/vfs_backend_archive.c
    src/config/config_defs.h
    src/config/config_types.h
    src/config/config_lexer.h
    src/config/config_lexer.c
    src/config/config_number.h
    src/config/config_number.c
    src/config/config_store.h
    src/config/config_store.c
    src/config/config_parser.h
    src/config/config_parser.c
    src/config/config_schema.h
    src/config/config_schema.c
    src/config/config_watcher.h
    src/config/config_watcher.c
    src/i18n/i18n_defs.h
    src/i18n/i18n_utf8.h
    src/i18n/i18n_utf8.c
    src/i18n/i18n_plural.h
    src/i18n/i18n_plural.c
    src/i18n/i18n_formatter.h
    src/i18n/i18n_formatter.c
    src/i18n/i18n_catalog.h
    src/i18n/i18n_catalog.c
    src/i18n/i18n_manifest.h
    src/i18n/i18n_manifest.c
    src/i18n/i18n_context.h
    src/i18n/i18n_context.c
    src/log/log_defs.h
    src/log/log_context.h
    src/log/log_context.c
    src/log/log_sink_memory.h
    src/log/log_sink_memory.c
    src/log/log_sink_vfs.h
    src/log/log_sink_vfs.c
)

add_dependencies(engine_data compliance_audit)

target_link_libraries(engine_data
    PUBLIC
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)

add_library(engine_backend_sdl3 INTERFACE)
target_link_libraries(engine_backend_sdl3
    INTERFACE
        SDL3::SDL3
)
