#include "input/test_input_manager.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_memory_defs.h"
#include "fixtures/fixture_vfs_config.h"
#include "framework/test_assertions.h"
#include "i18n/i18n_context.h"
#include "input/input_action_map.h"
#include "input/input_defs.h"
#include "input/input_manager.h"
#include "input/test_input_manager_defs.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"
#include "vfs/vfs_context.h"

static EngineResult input_mgr_oom_op(Allocator *allocator, void *user_data)
{
    InputManager *mgr = NULL;
    VfsContext *vfs = (VfsContext *)user_data;
    EngineResult status = input_manager_create(
        allocator, vfs, string_view_from_cstr(TEST_INPUT_MGR_VFS_URI), &mgr);
    if (status == ENGINE_RESULT_OK) {
        status = input_manager_destroy(mgr);
    }
    return status;
}

static void test_events_actions_and_axes(TestCaseContext *ctx)
{
    FixtureDataTriad triad = {0};
    InputManager *mgr = NULL;
    PlatformEvent ev = {0};
    StringId jump_id = U32_ZERO;
    StringId move_id = U32_ZERO;
    float mx = FLOAT_ZERO;
    float my = FLOAT_ZERO;
    InputBinding jump_bind = {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_SPACE, INPUT_AXIS_MAX};
    Axis2DDesc move_desc = {
        U32_ZERO,
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_D, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_A, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_W, INPUT_AXIS_MAX},
        {INPUT_BINDING_KEY, U32_ZERO, (uint32_t)PLATFORM_SCANCODE_S, INPUT_AXIS_MAX}};

    TEST_CHECK_OK(ctx, fixture_data_triad_create_mock(ctx->allocator, &triad));
    TEST_CHECK_OK(
        ctx,
        input_manager_create(
            ctx->allocator, &triad.vfs, string_view_from_cstr(TEST_INPUT_MGR_VFS_URI), &mgr));

    TEST_CHECK_OK(
        ctx,
        input_action_map_bind_action(
            input_manager_action_map(mgr), string_view_from_cstr(TEST_INPUT_MGR_ACTION_JUMP),
            &jump_bind, &jump_id));

    TEST_CHECK_OK(
        ctx,
        input_action_map_bind_axis_2d(
            input_manager_action_map(mgr), string_view_from_cstr(TEST_INPUT_MGR_AXIS_MOVE),
            &move_desc, &move_id));

    TEST_CHECK_FALSE(ctx, input_manager_is_action_down(mgr, jump_id));

    ev.type = PLATFORM_EVENT_KEY_DOWN;
    ev.data.key.scancode = PLATFORM_SCANCODE_SPACE;
    input_manager_process_event(mgr, &ev);

    TEST_CHECK_TRUE(ctx, input_manager_is_action_down(mgr, jump_id));
    TEST_CHECK_TRUE(ctx, input_manager_is_action_pressed(mgr, jump_id));

    ev.data.key.scancode = PLATFORM_SCANCODE_D;
    input_manager_process_event(mgr, &ev);
    input_manager_get_axis_2d(mgr, move_id, &mx, &my);
    TEST_CHECK_TRUE(ctx, mx == INPUT_AXIS_MAX);
    TEST_CHECK_TRUE(ctx, my == INPUT_AXIS_ZERO);

    TEST_CHECK_OK(ctx, input_manager_destroy(mgr));
    fixture_data_triad_destroy(&triad);
}

static void test_localized_prompt_and_oom(TestCaseContext *ctx)
{
    FixtureDataTriad triad = {0};
    InputManager *mgr = NULL;
    StringView prompt = {0};

    TEST_CHECK_OK(ctx, fixture_data_triad_create_mock(ctx->allocator, &triad));
    TEST_CHECK_OK(
        ctx,
        input_manager_create(
            ctx->allocator, &triad.vfs, string_view_from_cstr(TEST_INPUT_MGR_VFS_URI), &mgr));

    TEST_CHECK_OK(
        ctx,
        input_manager_get_action_prompt(
            mgr, triad.i18n, string_view_from_cstr(TEST_INPUT_MGR_PROMPT_KEY), &prompt));
    TEST_CHECK_STR_VIEW_EQ(ctx, prompt, string_view_from_cstr(TEST_INPUT_MGR_EXPECTED_PROMPT_TR));

    TEST_CHECK_OK(ctx, i18n_set_active_locale(triad.i18n, string_view_from_cstr(TEST_INPUT_MGR_LOCALE_EN)));
    TEST_CHECK_OK(
        ctx,
        input_manager_get_action_prompt(
            mgr, triad.i18n, string_view_from_cstr(TEST_INPUT_MGR_PROMPT_KEY), &prompt));
    TEST_CHECK_STR_VIEW_EQ(ctx, prompt, string_view_from_cstr(TEST_INPUT_MGR_EXPECTED_PROMPT_EN));

    TEST_CHECK_OK(ctx, input_manager_destroy(mgr));

    fixture_memory_run_oom_sweep(ctx, input_mgr_oom_op, &triad.vfs, FIXTURE_OOM_DEFAULT_MAX_CALLS);
    fixture_data_triad_destroy(&triad);
}

static const TestCaseDesc k_input_mgr_cases[] = {
    {TEST_CASE_INPUT_MGR_PIPELINE, test_events_actions_and_axes},
    {TEST_CASE_INPUT_MGR_PROMPT_AND_OOM, test_localized_prompt_and_oom}};

void test_input_manager_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_INPUT_MGR_SUITE_NAME;
    suite.cases = k_input_mgr_cases;
    suite.case_count = sizeof(k_input_mgr_cases) / sizeof(k_input_mgr_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
