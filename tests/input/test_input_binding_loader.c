#include "input/test_input_binding_loader.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "fixtures/fixture_vfs_config.h"
#include "framework/test_assertions.h"
#include "input/input_action_map.h"
#include "input/input_binding_loader.h"
#include "input/test_input_binding_loader_defs.h"
#include "platform/platform_defs.h"
#include "vfs/vfs_context.h"

static void test_spec_parsing(TestCaseContext *ctx)
{
    InputBinding b = {0};

    TEST_CHECK_OK(
        ctx,
        input_binding_loader_parse_binding(string_view_from_cstr(TEST_INPUT_LOADER_SPEC_KEY), &b));
    TEST_CHECK_TRUE(ctx, b.type == INPUT_BINDING_KEY);
    TEST_CHECK_TRUE(ctx, b.code == (uint32_t)PLATFORM_SCANCODE_SPACE);

    TEST_CHECK_OK(
        ctx,
        input_binding_loader_parse_binding(string_view_from_cstr(TEST_INPUT_LOADER_SPEC_MOUSE), &b));
    TEST_CHECK_TRUE(ctx, b.type == INPUT_BINDING_MOUSE_BUTTON);
    TEST_CHECK_TRUE(ctx, b.code == (uint32_t)PLATFORM_MOUSE_BUTTON_LEFT);

    TEST_CHECK_OK(
        ctx,
        input_binding_loader_parse_binding(string_view_from_cstr(TEST_INPUT_LOADER_SPEC_GP), &b));
    TEST_CHECK_TRUE(ctx, b.type == INPUT_BINDING_GAMEPAD_BUTTON);
    TEST_CHECK_TRUE(ctx, b.code == (uint32_t)PLATFORM_GAMEPAD_BUTTON_SOUTH);

    TEST_CHECK_RESULT(
        ctx,
        input_binding_loader_parse_binding(string_view_from_cstr(TEST_INPUT_LOADER_SPEC_INVALID), &b),
        ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(
        ctx,
        input_binding_loader_parse_binding(string_view_empty(), &b),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx,
        input_binding_loader_parse_binding(string_view_from_cstr(TEST_INPUT_LOADER_SPEC_KEY), NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_text_and_vfs_config(TestCaseContext *ctx)
{
    InputActionMap *map = NULL;

    TEST_CHECK_OK(ctx, input_action_map_create(ctx->allocator, &map));
    TEST_CHECK_OK(
        ctx,
        input_binding_loader_load_text(map, string_view_from_cstr(TEST_INPUT_LOADER_CFG_TEXT)));
    TEST_CHECK_OK(ctx, input_action_map_destroy(map));

    FixtureDataTriad triad = {0};
    TEST_CHECK_OK(ctx, fixture_data_triad_create_mock(ctx->allocator, &triad));
    TEST_CHECK_OK(ctx, input_action_map_create(ctx->allocator, &map));
    TEST_CHECK_OK(
        ctx,
        input_binding_loader_load_vfs(
            map, &triad.vfs, string_view_from_cstr(TEST_INPUT_LOADER_VFS_URI), ctx->allocator));

    TEST_CHECK_OK(ctx, input_action_map_destroy(map));
    fixture_data_triad_destroy(&triad);
}

static const TestCaseDesc k_input_loader_cases[] = {
    {TEST_CASE_INPUT_LOADER_SPEC_PARSING, test_spec_parsing},
    {TEST_CASE_INPUT_LOADER_TEXT_AND_VFS, test_text_and_vfs_config}};

void test_input_binding_loader_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_INPUT_LOADER_SUITE_NAME;
    suite.cases = k_input_loader_cases;
    suite.case_count = sizeof(k_input_loader_cases) / sizeof(k_input_loader_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
