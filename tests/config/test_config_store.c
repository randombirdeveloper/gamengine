#include "config/test_config_store.h"
#include "config/config_defs.h"
#include "config/config_store.h"
#include "config/test_config_store_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_defs.h"

static EngineResult store_oom_op(Allocator *failing_alloc, void *user_data)
{
    ConfigStore *store = NULL;
    ConfigValue elems[TEST_CFG_ARRAY_LEN] = {0};
    ConfigValue arr_val = {0};
    EngineResult st = config_store_create(failing_alloc, &store);
    (void)user_data;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    elems[INDEX_FIRST].type = CONFIG_VALUE_TYPE_INT64;
    elems[INDEX_FIRST].int64_val = TEST_CFG_ELEM_A;
    elems[INDEX_SECOND].type = CONFIG_VALUE_TYPE_INT64;
    elems[INDEX_SECOND].int64_val = TEST_CFG_ELEM_B;
    st = config_store_make_array(store, CONFIG_VALUE_TYPE_INT64, elems, TEST_CFG_ARRAY_LEN, &arr_val);
    if (st == ENGINE_RESULT_OK) {
        st = config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_LAYERS), arr_val);
    }
    engine_result_ignore(config_store_destroy(store));
    return st;
}

static void test_typed_set_overwrite_and_getters(TestCaseContext *ctx)
{
    ConfigStore *store = NULL;
    ConfigValue val = {0};
    ConfigValue elems[TEST_CFG_ARRAY_LEN] = {0};
    bool out_b = false;
    int64_t out_i = (int64_t)SIZE_ZERO;
    double out_f = TEST_CFG_GRAV_X;
    StringView out_s = {0};
    double out_vec[CONFIG_VEC3_ARITY] = {0};
    const ConfigValue *out_arr = NULL;
    size_t out_cnt = SIZE_ZERO;

    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));

    val = (ConfigValue)CORE_ZERO_INIT;
    val.type = CONFIG_VALUE_TYPE_BOOL;
    val.bool_val = true;
    TEST_CHECK_OK(ctx, config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_VSYNC), val));

    val = (ConfigValue)CORE_ZERO_INIT;
    val.type = CONFIG_VALUE_TYPE_INT64;
    val.int64_val = TEST_CFG_VAL_WIDTH_1;
    TEST_CHECK_OK(ctx, config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_WIDTH), val));
    val.int64_val = TEST_CFG_VAL_WIDTH_2;
    TEST_CHECK_OK(ctx, config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_WIDTH), val));

    val = (ConfigValue)CORE_ZERO_INIT;
    val.type = CONFIG_VALUE_TYPE_FLOAT64;
    val.float64_val = TEST_CFG_VAL_HZ;
    TEST_CHECK_OK(ctx, config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_HZ), val));

    val = (ConfigValue)CORE_ZERO_INIT;
    val.type = CONFIG_VALUE_TYPE_STRING;
    TEST_CHECK_OK(ctx, config_store_intern_string(store, string_view_from_cstr(TEST_CFG_VAL_TITLE), &val.string_val));
    TEST_CHECK_OK(ctx, config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_TITLE), val));

    val = (ConfigValue)CORE_ZERO_INIT;
    val.type = CONFIG_VALUE_TYPE_VEC3;
    val.tuple_arity = CONFIG_VEC3_ARITY;
    val.tuple_elems[INDEX_FIRST] = TEST_CFG_GRAV_X;
    val.tuple_elems[INDEX_SECOND] = TEST_CFG_GRAV_Y;
    val.tuple_elems[INDEX_SECOND + SIZE_ONE] = TEST_CFG_GRAV_Z;
    TEST_CHECK_OK(ctx, config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_GRAVITY), val));

    elems[INDEX_FIRST].type = CONFIG_VALUE_TYPE_INT64;
    elems[INDEX_FIRST].int64_val = TEST_CFG_ELEM_A;
    elems[INDEX_SECOND].type = CONFIG_VALUE_TYPE_INT64;
    elems[INDEX_SECOND].int64_val = TEST_CFG_ELEM_B;
    TEST_CHECK_OK(ctx, config_store_make_array(store, CONFIG_VALUE_TYPE_INT64, elems, TEST_CFG_ARRAY_LEN, &val));
    TEST_CHECK_OK(ctx, config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_LAYERS), val));

    TEST_CHECK_OK(ctx, config_store_get_bool(store, string_view_from_cstr(TEST_CFG_KEY_VSYNC), &out_b));
    TEST_CHECK_TRUE(ctx, out_b);
    TEST_CHECK_OK(ctx, config_store_get_int64(store, string_view_from_cstr(TEST_CFG_KEY_WIDTH), &out_i));
    TEST_CHECK_I64_EQ(ctx, out_i, TEST_CFG_VAL_WIDTH_2);
    TEST_CHECK_OK(ctx, config_store_get_float64(store, string_view_from_cstr(TEST_CFG_KEY_HZ), &out_f));
    TEST_CHECK_DOUBLE_NEAR(ctx, out_f, TEST_CFG_VAL_HZ, TEST_DOUBLE_EPSILON);
    TEST_CHECK_OK(ctx, config_store_get_string(store, string_view_from_cstr(TEST_CFG_KEY_TITLE), &out_s));
    TEST_CHECK_STR_VIEW_EQ(ctx, out_s, string_view_from_cstr(TEST_CFG_VAL_TITLE));
    TEST_CHECK_OK(ctx, config_store_get_tuple(store, string_view_from_cstr(TEST_CFG_KEY_GRAVITY), CONFIG_VEC3_ARITY, out_vec));
    TEST_CHECK_DOUBLE_NEAR(ctx, out_vec[INDEX_SECOND], TEST_CFG_GRAV_Y, TEST_DOUBLE_EPSILON);
    TEST_CHECK_OK(ctx, config_store_get_array(store, string_view_from_cstr(TEST_CFG_KEY_LAYERS), &out_arr, &out_cnt));
    TEST_CHECK_SIZE_EQ(ctx, out_cnt, TEST_CFG_ARRAY_LEN);

    TEST_CHECK_OK(ctx, config_store_destroy(store));
}

static void test_type_mismatch_missing_and_oom(TestCaseContext *ctx)
{
    ConfigStore *store = NULL;
    ConfigValue val = {0};
    bool out_b = false;

    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));
    val.type = CONFIG_VALUE_TYPE_INT64;
    val.int64_val = TEST_CFG_VAL_WIDTH_1;
    TEST_CHECK_OK(ctx, config_store_set(store, string_view_from_cstr(TEST_CFG_KEY_WIDTH), val));

    TEST_CHECK_RESULT(
        ctx, config_store_get_bool(store, string_view_from_cstr(TEST_CFG_KEY_WIDTH), &out_b),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(
        ctx, config_store_get_bool(store, string_view_from_cstr(TEST_CFG_KEY_MISSING), &out_b),
        ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, config_store_destroy(store));
    fixture_memory_run_oom_sweep(ctx, store_oom_op, NULL, FIXTURE_OOM_DEFAULT_MAX_CALLS);
}

static const TestCaseDesc k_cfg_store_cases[] = {
    {TEST_CASE_CFG_STORE_TYPED_CRUD, test_typed_set_overwrite_and_getters},
    {TEST_CASE_CFG_STORE_MISMATCH_AND_OOM, test_type_mismatch_missing_and_oom}};

void test_config_store_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_CFG_STORE_SUITE_NAME;
    suite.cases = k_cfg_store_cases;
    suite.case_count = sizeof(k_cfg_store_cases) / sizeof(k_cfg_store_cases[INDEX_FIRST]);
    (void)test_runner_register_suite(runner, &suite);
}
