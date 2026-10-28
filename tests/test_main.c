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
#include "memory/test_allocator.h"
#include "memory/test_failing_allocator.h"
#include "memory/test_frame_arena.h"
#include "memory/test_freelist_allocator.h"
#include "memory/test_linear_arena.h"
#include "memory/test_os_memory_backend.h"
#include "memory/test_pool_allocator.h"
#include "memory/test_tracking_allocator.h"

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

    return test_runner_execute(&runner, argc, argv);
}
