#include "input/test_input_binding_prompt.h"
#include "core/core_defs.h"
#include "fixtures/fixture_vfs_config.h"
#include "framework/test_assertions.h"
#include "input/input_binding_prompt.h"
#include "input/test_input_binding_prompt_defs.h"

static void test_rebind(TestCaseContext *context)
{
    FixtureDataTriad fixture = {0};
    InputActionMap *map = NULL;
    TEST_CHECK_OK(context, fixture_data_triad_create_mock(context->allocator, &fixture));
    TEST_CHECK_OK(context, input_action_map_create(context->allocator, &map));
    InputBinding binding = {INPUT_BINDING_KEY, U32_ZERO, PLATFORM_SCANCODE_E, INPUT_AXIS_MAX};
    StringView action = string_view_from_cstr(TEST_BINDING_PROMPT_ACTION);
    TEST_CHECK_OK(context, input_action_map_bind_action(map, action, &binding, NULL));
    StringView label = {0};
    TEST_CHECK_OK(context, input_binding_prompt_get(map, fixture.i18n, action, &label));
    TEST_CHECK_STR_VIEW_EQ(context, label, string_view_from_cstr(TEST_BINDING_PROMPT_E));
    binding.code = PLATFORM_SCANCODE_F;
    TEST_CHECK_OK(context, input_action_map_rebind_action(map, action, &binding));
    TEST_CHECK_OK(context, input_binding_prompt_get(map, fixture.i18n, action, &label));
    TEST_CHECK_STR_VIEW_EQ(context, label, string_view_from_cstr(TEST_BINDING_PROMPT_F));
    InputActionDesc description = {0};
    TEST_CHECK_OK(context, input_action_map_find_action(map, action, &description));
    TEST_CHECK_U64_EQ(context, description.binding_count, SIZE_ONE);
    TEST_CHECK_U32_EQ(context, description.bindings[INDEX_FIRST].code, PLATFORM_SCANCODE_F);
    binding.code = PLATFORM_SCANCODE_SPACE;
    TEST_CHECK_OK(context, input_action_map_rebind_action(map, action, &binding));
    TEST_CHECK_OK(context, input_binding_prompt_get(map, fixture.i18n, action, &label));
    TEST_CHECK_STR_VIEW_EQ(context, label, string_view_from_cstr(TEST_BINDING_PROMPT_SPACE_TR));
    TEST_CHECK_OK(context, i18n_set_active_locale(fixture.i18n, string_view_from_cstr(TEST_BINDING_PROMPT_EN)));
    TEST_CHECK_OK(context, input_binding_prompt_get(map, fixture.i18n, action, &label));
    TEST_CHECK_STR_VIEW_EQ(context, label, string_view_from_cstr(TEST_BINDING_PROMPT_SPACE));
    TEST_CHECK_RESULT(context, input_binding_prompt_get(NULL, fixture.i18n, action, &label), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, input_action_map_find_action(map, action, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, input_action_map_rebind_action(map, action, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, input_action_map_destroy(map));
    fixture_data_triad_destroy(&fixture);
}

void test_input_binding_prompt_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_BINDING_PROMPT_CASE, test_rebind}};
    TestSuiteDesc suite = {TEST_BINDING_PROMPT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
