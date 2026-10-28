#include "containers/test_slot_map.h"
#include "containers/handle_defs.h"
#include "containers/slot_map.h"
#include "containers/test_slot_map_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"

static EngineResult slot_map_oom_operation(Allocator *failing_alloc, void *user_data)
{
    SlotMap map = {0};
    SlotMapConfig cfg = {0};
    size_t idx = INDEX_FIRST;
    EngineResult status = ENGINE_RESULT_OK;
    (void)user_data;

    cfg.payload_stride_bytes = sizeof(uint64_t);
    cfg.payload_alignment_bytes = sizeof(uint64_t);
    cfg.initial_capacity = TEST_SM_INIT_CAP;
    cfg.resource_type_id = TEST_SM_TYPE_ENTITY;

    status = slot_map_create(failing_alloc, &cfg, &map);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (idx = INDEX_FIRST; idx < TEST_SM_OOM_INSERT_COUNT; idx += INDEX_STEP) {
        uint64_t payload = (uint64_t)idx;
        ResourceHandle handle = {0};
        status = slot_map_insert(&map, &payload, &handle);
        if (status != ENGINE_RESULT_OK) {
            EngineResult cleanup_status = slot_map_destroy(&map);
            (void)cleanup_status;
            return status;
        }
    }
    return slot_map_destroy(&map);
}

static void test_insert_remove_stale_and_remap(TestCaseContext *ctx)
{
    SlotMap map = {0};
    SlotMapConfig cfg = {0};
    uint64_t val_a = TEST_SM_PAYLOAD_A;
    uint64_t val_b = TEST_SM_PAYLOAD_B;
    uint64_t val_c = TEST_SM_PAYLOAD_C;
    uint64_t val_d = TEST_SM_PAYLOAD_D;
    uint64_t removed_val = U64_ZERO;
    ResourceHandle h_a = {0};
    ResourceHandle h_b = {0};
    ResourceHandle h_c = {0};
    ResourceHandle h_d = {0};
    ResourceHandle dense_zero_h = {0};
    const uint64_t *resolved_c = NULL;
    uint64_t *mut_b = NULL;

    cfg.payload_stride_bytes = sizeof(uint64_t);
    cfg.payload_alignment_bytes = sizeof(uint64_t);
    cfg.initial_capacity = SIZE_ZERO;
    cfg.resource_type_id = TEST_SM_TYPE_ENTITY;

    TEST_CHECK_OK(ctx, slot_map_create(ctx->allocator, &cfg, &map));
    TEST_CHECK_OK(ctx, slot_map_insert(&map, &val_a, &h_a));
    TEST_CHECK_OK(ctx, slot_map_insert(&map, &val_b, &h_b));
    TEST_CHECK_OK(ctx, slot_map_insert(&map, &val_c, &h_c));
    TEST_CHECK_SIZE_EQ(ctx, slot_map_active_count(&map), TEST_SM_COUNT_THREE);

    TEST_CHECK_OK(ctx, slot_map_remove(&map, h_a, &removed_val));
    TEST_CHECK_U64_EQ(ctx, removed_val, TEST_SM_PAYLOAD_A);
    TEST_CHECK_FALSE(ctx, slot_map_is_alive(&map, h_a));
    TEST_CHECK_RESULT(
        ctx,
        slot_map_resolve_const(&map, h_a, (const void **)&resolved_c),
        ENGINE_RESULT_ERR_STALE_HANDLE);
    TEST_CHECK_RESULT(ctx, slot_map_remove(&map, h_a, NULL), ENGINE_RESULT_ERR_STALE_HANDLE);

    TEST_CHECK_OK(ctx, slot_map_resolve_const(&map, h_c, (const void **)&resolved_c));
    TEST_CHECK_U64_EQ(ctx, *resolved_c, TEST_SM_PAYLOAD_C);
    TEST_CHECK_OK(ctx, slot_map_handle_at_dense_index(&map, INDEX_FIRST, &dense_zero_h));
    TEST_CHECK_TRUE(ctx, resource_handle_equals(dense_zero_h, h_c));

    TEST_CHECK_OK(ctx, slot_map_insert(&map, &val_d, &h_d));
    TEST_CHECK_U32_EQ(ctx, h_d.slot_index, h_a.slot_index);
    TEST_CHECK_TRUE(ctx, h_d.generation > h_a.generation);
    TEST_CHECK_FALSE(ctx, slot_map_is_alive(&map, h_a));
    TEST_CHECK_TRUE(ctx, slot_map_is_alive(&map, h_d));

    TEST_CHECK_OK(ctx, slot_map_resolve_mutable(&map, h_b, (void **)&mut_b));
    *mut_b = TEST_SM_PAYLOAD_D;
    TEST_CHECK_NOT_NULL(ctx, slot_map_dense_data_mutable(&map));
    TEST_CHECK_NOT_NULL(ctx, slot_map_dense_data_const(&map));

    TEST_CHECK_OK(ctx, slot_map_destroy(&map));
}

static void test_clear_guards_and_oom(TestCaseContext *ctx)
{
    SlotMap map = {0};
    SlotMapConfig cfg = {0};
    uint64_t val = TEST_SM_PAYLOAD_A;
    ResourceHandle h1 = {0};
    ResourceHandle wrong_type = resource_handle_make(U32_ZERO, HANDLE_INITIAL_GENERATION, TEST_SM_TYPE_OTHER);

    TEST_CHECK_RESULT(ctx, slot_map_create(ctx->allocator, &cfg, &map), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    cfg.payload_stride_bytes = sizeof(uint64_t);
    cfg.payload_alignment_bytes = sizeof(uint64_t);
    cfg.resource_type_id = TEST_SM_TYPE_ENTITY;

    TEST_CHECK_OK(ctx, slot_map_create(ctx->allocator, &cfg, &map));
    TEST_CHECK_OK(ctx, slot_map_insert(&map, &val, &h1));
    TEST_CHECK_FALSE(ctx, slot_map_is_alive(&map, wrong_type));

    slot_map_clear(&map);
    TEST_CHECK_SIZE_EQ(ctx, slot_map_active_count(&map), SIZE_ZERO);
    TEST_CHECK_FALSE(ctx, slot_map_is_alive(&map, h1));
    TEST_CHECK_OK(ctx, slot_map_destroy(&map));

    fixture_memory_run_oom_sweep(ctx, slot_map_oom_operation, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_slot_map_cases[] = {
    {TEST_CASE_SM_INSERT_REMOVE_STALE_AND_REMAP, test_insert_remove_stale_and_remap},
    {TEST_CASE_SM_CLEAR_GUARDS_AND_OOM, test_clear_guards_and_oom}
};

void test_slot_map_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SLOT_MAP_SUITE_NAME;
    suite.cases = k_slot_map_cases;
    suite.case_count = sizeof(k_slot_map_cases) / sizeof(k_slot_map_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
