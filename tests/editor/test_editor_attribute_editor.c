#include "editor/test_editor_attribute_editor.h"
#include <string.h>
#include "editor/editor_attribute_editor.h"
#include "editor/test_editor_attribute_editor_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"

static void test_attr_editor_target_and_foldouts(TestCaseContext *ctx)
{
    EditorAttributeEditor ed;
    EngineResult res = editor_attr_editor_init(&ed);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, ed.has_target);
    TEST_CHECK_TRUE(ctx, editor_attr_editor_is_foldout_open(&ed, ATTR_SECTION_TRANSFORM));

    Handle h = resource_handle_make(TEST_ATTR_SLOT, TEST_ATTR_GEN, TEST_ATTR_TYPE);
    res = editor_attr_editor_set_target(&ed, h);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, ed.has_target);

    res = editor_attr_editor_toggle_foldout(&ed, ATTR_SECTION_TRANSFORM);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_attr_editor_is_foldout_open(&ed, ATTR_SECTION_TRANSFORM));

    res = editor_attr_editor_clear_target(&ed);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, ed.has_target);
}

static void test_attr_editor_bind_and_params(TestCaseContext *ctx)
{
    EditorAttributeEditor ed;
    TEST_CHECK_OK(ctx, editor_attr_editor_init(&ed));

    EngineResult res = editor_attr_editor_bind_script(&ed, TEST_ATTR_SCRIPT_NAME);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, ed.has_script);
    TEST_CHECK_CSTR_EQ(ctx, ed.bound_script, TEST_ATTR_SCRIPT_NAME);
    TEST_CHECK_TRUE(ctx, ed.param_count > ATTR_ZERO_SZ);

    const char *key = NULL;
    float val = 0.0f;
    res = editor_attr_editor_get_param(&ed, ATTR_ZERO_SZ, &key, &val);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, key);
    TEST_CHECK_CSTR_EQ(ctx, key, ATTR_KEY_MOVE_SPEED);
    TEST_CHECK_FLOAT_NEAR(ctx, val, ATTR_DEF_MOVE_SPEED, MATH_EPSILON_F32);

    res = editor_attr_editor_set_param(&ed, ATTR_ZERO_SZ, TEST_ATTR_CUSTOM_KEY, TEST_ATTR_CUSTOM_VAL);
    TEST_CHECK_OK(ctx, res);
    res = editor_attr_editor_get_param(&ed, ATTR_ZERO_SZ, &key, &val);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_CSTR_EQ(ctx, key, TEST_ATTR_CUSTOM_KEY);
    TEST_CHECK_FLOAT_NEAR(ctx, val, TEST_ATTR_CUSTOM_VAL, MATH_EPSILON_F32);

    res = editor_attr_editor_unbind_script(&ed);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, ed.has_script);
}

static void test_attr_editor_invalid_arguments(TestCaseContext *ctx)
{
    EditorAttributeEditor ed;
    TEST_CHECK_OK(ctx, editor_attr_editor_init(&ed));

    Handle invalid_h = {0};
    const char *key = NULL;
    float val = 0.0f;

    TEST_CHECK_RESULT(ctx, editor_attr_editor_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_set_target(NULL, invalid_h), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_set_target(&ed, invalid_h), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_clear_target(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_bind_script(NULL, TEST_ATTR_SCRIPT_NAME), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_bind_script(&ed, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_unbind_script(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_set_param(NULL, ATTR_ZERO_SZ, TEST_ATTR_CUSTOM_KEY, val), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_set_param(&ed, ATTR_ZERO_SZ, NULL, val), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_set_param(&ed, TEST_ATTR_OOB_INDEX, TEST_ATTR_CUSTOM_KEY, val), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_get_param(NULL, ATTR_ZERO_SZ, &key, &val), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_get_param(&ed, ATTR_ZERO_SZ, NULL, &val), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_get_param(&ed, ATTR_ZERO_SZ, &key, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_get_param(&ed, TEST_ATTR_OOB_INDEX, &key, &val), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_toggle_foldout(NULL, ATTR_SECTION_TRANSFORM), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_attr_editor_toggle_foldout(&ed, TEST_ATTR_OOB_INDEX), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_attr_editor_is_foldout_open(NULL, ATTR_SECTION_TRANSFORM));
    TEST_CHECK_FALSE(ctx, editor_attr_editor_is_foldout_open(&ed, TEST_ATTR_OOB_INDEX));
}

static const TestCaseDesc ATTR_TEST_CASES[] = {
    { TEST_CASE_ATTR_TARGET, test_attr_editor_target_and_foldouts },
    { TEST_CASE_ATTR_BIND, test_attr_editor_bind_and_params },
    { TEST_CASE_ATTR_INVALID, test_attr_editor_invalid_arguments }
};

void test_editor_attribute_editor_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_ATTR_EDITOR_SUITE_NAME,
        .cases = ATTR_TEST_CASES,
        .case_count = (size_t)(sizeof(ATTR_TEST_CASES) / sizeof(ATTR_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
