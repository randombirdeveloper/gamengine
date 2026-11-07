#include "test_suites_foundation.h"
#include "debug/test_frame_snapshot.h"
#include "containers/test_dense_array.h"
#include "containers/test_handle.h"
#include "containers/test_hash_table.h"
#include "containers/test_ring_buffer.h"
#include "containers/test_slot_map.h"
#include "containers/test_string_intern.h"
#include "core/test_clock_source.h"
#include "core/test_engine_app.h"
#include "core/test_engine_app_scene.h"
#include "core/test_engine_bootstrap_mounts.h"
#include "core/test_engine_run_options.h"
#include "debug/test_frame_telemetry.h"
#include "core/test_engine_app_pacer.h"
#include "core/test_game_module.h"
#include "core/test_game_module_loader.h"
#include "core/test_engine_game_runtime.h"
#include "core/test_engine_bootstrap.h"
#include "core/test_engine_subsystems.h"
#include "core/test_engine_result.h"
#include "core/test_hash_fnv1a.h"
#include "core/test_sha256.h"
#include "core/test_string_view.h"
#include "core/test_time_accumulator.h"
#include "core/test_job_system.h"
#include "log/test_log_context.h"
#include "log/test_log_sink_memory.h"
#include "log/test_log_sink_vfs.h"
#include "math/test_aabb3.h"
#include "math/test_frustum.h"
#include "math/test_mat4.h"
#include "math/test_quat.h"
#include "math/test_random_pcg.h"
#include "math/test_ray3.h"
#include "math/test_scalar_ops.h"
#include "math/test_transform2d_adapter.h"
#include "math/test_transform3d.h"
#include "math/test_vec2.h"
#include "math/test_vec3.h"
#include "math/test_vec4.h"
#include "memory/test_allocator.h"
#include "memory/test_failing_allocator.h"
#include "memory/test_frame_arena.h"
#include "memory/test_freelist_allocator.h"
#include "memory/test_linear_arena.h"
#include "memory/test_os_memory_backend.h"
#include "memory/test_pool_allocator.h"
#include "memory/test_tracking_allocator.h"

void test_suites_foundation_register(TestRunner *runner)
{
    test_frame_snapshot_register_suite(runner);
    test_engine_result_register_suite(runner);
    test_string_view_register_suite(runner);
    test_hash_fnv1a_register_suite(runner);
    test_sha256_register_suite(runner);
    test_clock_source_register_suite(runner);
    test_time_accumulator_register_suite(runner);
    test_job_system_register_suite(runner);
    test_engine_app_register_suite(runner);
    test_engine_app_scene_register_suite(runner);
    test_engine_bootstrap_mounts_register_suite(runner);
    test_engine_run_options_register_suite(runner);
    test_frame_telemetry_register_suite(runner);
    test_engine_app_pacer_register_suite(runner);
    test_game_module_register_suite(runner);
    test_game_module_loader_register_suite(runner);
    test_engine_game_runtime_register_suite(runner);
    test_engine_bootstrap_register_suite(runner);
    test_engine_subsystems_register_suite(runner);

    test_allocator_register_suite(runner);
    test_os_memory_backend_register_suite(runner);
    test_tracking_allocator_register_suite(runner);
    test_failing_allocator_register_suite(runner);
    test_linear_arena_register_suite(runner);
    test_frame_arena_register_suite(runner);
    test_pool_allocator_register_suite(runner);
    test_freelist_allocator_register_suite(runner);

    test_handle_register_suite(runner);
    test_dense_array_register_suite(runner);
    test_slot_map_register_suite(runner);
    test_hash_table_register_suite(runner);
    test_string_intern_register_suite(runner);
    test_ring_buffer_register_suite(runner);

    test_scalar_ops_register_suite(runner);
    test_random_pcg_register_suite(runner);
    test_vec2_register_suite(runner);
    test_vec3_register_suite(runner);
    test_vec4_register_suite(runner);
    test_quat_register_suite(runner);
    test_mat4_register_suite(runner);
    test_aabb3_register_suite(runner);
    test_ray3_register_suite(runner);
    test_frustum_register_suite(runner);
    test_transform3d_register_suite(runner);
    test_transform2d_adapter_register_suite(runner);

    test_log_context_register_suite(runner);
    test_log_sink_memory_register_suite(runner);
    test_log_sink_vfs_register_suite(runner);
}
