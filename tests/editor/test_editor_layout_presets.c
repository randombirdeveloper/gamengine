#include "editor/test_editor_layout_presets.h"
#include <string.h>
#include "editor/editor_layout_presets.h"
#include "editor/test_editor_layout_presets_defs.h"
#include "framework/test_assertions.h"

static void test_layout_apply_all_presets(TestCaseContext *ctx)
{
    EditorDockspace ds;
    TEST_CHECK_OK(ctx, editor_dockspace_init(&ds, ctx->allocator));
    UiRect bounds = { 0.0f, 0.0f, TEST_LAYOUT_CONTAINER_W, TEST_LAYOUT_CONTAINER_H };
    TEST_CHECK_OK(ctx, editor_dockspace_set_container_bounds(&ds, bounds));

    EngineResult res = editor_layout_apply_preset(&ds, EDITOR_LAYOUT_DEFAULT);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FLOAT_NEAR(ctx, ds.left_ratio, LAYOUT_RATIO_DEF_LEFT, MATH_EPSILON_F32);

    res = editor_layout_apply_preset(&ds, EDITOR_LAYOUT_2_BY_3);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FLOAT_NEAR(ctx, ds.left_ratio, LAYOUT_RATIO_2BY3_LEFT, MATH_EPSILON_F32);

    res = editor_layout_apply_preset(&ds, EDITOR_LAYOUT_TALL);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FLOAT_NEAR(ctx, ds.left_ratio, LAYOUT_RATIO_TALL_LEFT, MATH_EPSILON_F32);

    res = editor_layout_apply_preset(&ds, EDITOR_LAYOUT_WIDE);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FLOAT_NEAR(ctx, ds.left_ratio, LAYOUT_RATIO_WIDE_LEFT, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, editor_dockspace_cleanup(&ds));
}

static void test_layout_cycle_and_names(TestCaseContext *ctx)
{
    TEST_CHECK_CSTR_EQ(ctx, editor_layout_preset_name(EDITOR_LAYOUT_DEFAULT), LAYOUT_NAME_DEFAULT);
    TEST_CHECK_CSTR_EQ(ctx, editor_layout_preset_name(EDITOR_LAYOUT_2_BY_3), LAYOUT_NAME_2_BY_3);
    TEST_CHECK_CSTR_EQ(ctx, editor_layout_preset_name(EDITOR_LAYOUT_TALL), LAYOUT_NAME_TALL);
    TEST_CHECK_CSTR_EQ(ctx, editor_layout_preset_name(EDITOR_LAYOUT_WIDE), LAYOUT_NAME_WIDE);

    EditorLayoutPreset p = EDITOR_LAYOUT_DEFAULT;
    p = editor_layout_next_preset(p);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)p, (uint32_t)EDITOR_LAYOUT_2_BY_3);
    p = editor_layout_next_preset(p);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)p, (uint32_t)EDITOR_LAYOUT_TALL);
    p = editor_layout_next_preset(p);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)p, (uint32_t)EDITOR_LAYOUT_WIDE);
    p = editor_layout_next_preset(p);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)p, (uint32_t)EDITOR_LAYOUT_DEFAULT);
}

static void test_layout_invalid_arguments(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, editor_layout_apply_preset(NULL, EDITOR_LAYOUT_DEFAULT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    EditorDockspace ds;
    TEST_CHECK_OK(ctx, editor_dockspace_init(&ds, ctx->allocator));
    TEST_CHECK_RESULT(ctx, editor_layout_apply_preset(&ds, TEST_LAYOUT_INVALID_PRESET), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, editor_dockspace_cleanup(&ds));
}

static const TestCaseDesc LAYOUT_TEST_CASES[] = {
    { TEST_CASE_LAYOUT_APPLY, test_layout_apply_all_presets },
    { TEST_CASE_LAYOUT_CYCLE, test_layout_cycle_and_names },
    { TEST_CASE_LAYOUT_INVALID, test_layout_invalid_arguments }
};

void test_editor_layout_presets_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_LAYOUT_PRESETS_SUITE_NAME,
        .cases = LAYOUT_TEST_CASES,
        .case_count = (size_t)(sizeof(LAYOUT_TEST_CASES) / sizeof(LAYOUT_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
