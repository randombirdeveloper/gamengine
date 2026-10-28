#include "config/test_config_lexer.h"
#include "config/test_config_number.h"
#include "config/test_config_parser.h"
#include "config/test_config_schema.h"
#include "config/test_config_store.h"
#include "config/test_config_watcher.h"
#include "containers/test_dense_array.h"
#include "containers/test_handle.h"
#include "containers/test_hash_table.h"
#include "containers/test_ring_buffer.h"
#include "containers/test_slot_map.h"
#include "containers/test_string_intern.h"
#include "core/test_engine_result.h"
#include "core/test_hash_fnv1a.h"
#include "core/test_string_view.h"
#include "framework/test_runner.h"
#include "i18n/test_i18n_catalog.h"
#include "i18n/test_i18n_context.h"
#include "i18n/test_i18n_formatter.h"
#include "i18n/test_i18n_manifest.h"
#include "i18n/test_i18n_plural.h"
#include "i18n/test_i18n_utf8.h"
#include "integration/test_vfs_config_i18n_pipeline.h"
#include "log/test_log_context.h"
#include "log/test_log_sink_memory.h"
#include "log/test_log_sink_vfs.h"
#include "memory/test_allocator.h"
#include "memory/test_failing_allocator.h"
#include "memory/test_frame_arena.h"
#include "memory/test_freelist_allocator.h"
#include "memory/test_linear_arena.h"
#include "memory/test_os_memory_backend.h"
#include "memory/test_pool_allocator.h"
#include "memory/test_tracking_allocator.h"
#include "vfs/test_vfs_archive_format.h"
#include "vfs/test_vfs_backend.h"
#include "vfs/test_vfs_backend_archive.h"
#include "vfs/test_vfs_backend_mock.h"
#include "vfs/test_vfs_backend_os.h"
#include "vfs/test_vfs_context.h"
#include "vfs/test_vfs_path.h"

int main(int argc, char **argv)
{
    TestRunner runner = {0};

    test_runner_init(&runner);

    test_engine_result_register_suite(&runner);
    test_string_view_register_suite(&runner);
    test_hash_fnv1a_register_suite(&runner);

    test_allocator_register_suite(&runner);
    test_os_memory_backend_register_suite(&runner);
    test_tracking_allocator_register_suite(&runner);
    test_failing_allocator_register_suite(&runner);
    test_linear_arena_register_suite(&runner);
    test_frame_arena_register_suite(&runner);
    test_pool_allocator_register_suite(&runner);
    test_freelist_allocator_register_suite(&runner);

    test_handle_register_suite(&runner);
    test_dense_array_register_suite(&runner);
    test_slot_map_register_suite(&runner);
    test_hash_table_register_suite(&runner);
    test_string_intern_register_suite(&runner);
    test_ring_buffer_register_suite(&runner);

    test_vfs_path_register_suite(&runner);
    test_vfs_backend_register_suite(&runner);
    test_vfs_context_register_suite(&runner);
    test_vfs_backend_mock_register_suite(&runner);
    test_vfs_backend_os_register_suite(&runner);
    test_vfs_archive_format_register_suite(&runner);
    test_vfs_backend_archive_register_suite(&runner);

    test_config_lexer_register_suite(&runner);
    test_config_number_register_suite(&runner);
    test_config_store_register_suite(&runner);
    test_config_parser_register_suite(&runner);
    test_config_schema_register_suite(&runner);
    test_config_watcher_register_suite(&runner);

    test_i18n_utf8_register_suite(&runner);
    test_i18n_plural_register_suite(&runner);
    test_i18n_formatter_register_suite(&runner);
    test_i18n_catalog_register_suite(&runner);
    test_i18n_manifest_register_suite(&runner);
    test_i18n_context_register_suite(&runner);

    test_log_context_register_suite(&runner);
    test_log_sink_memory_register_suite(&runner);
    test_log_sink_vfs_register_suite(&runner);

    test_vfs_config_i18n_pipeline_register_suite(&runner);

    return test_runner_execute(&runner, argc, argv);
}
