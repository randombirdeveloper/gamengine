#include "ui/test_ui_layout.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "ui/test_ui_layout_defs.h"
#include "ui/ui_layout.h"

static void test_ui_layout_anchors_and_pivot(TestCaseContext *ctx)
{
    UiRect parent = { UI_FLOAT_ZERO, UI_FLOAT_ZERO, TEST_LAYOUT_PARENT_W, TEST_LAYOUT_PARENT_H };
    UiTransform tf = {0};
    TEST_CHECK_OK(ctx, ui_layout_transform_default(&tf));

    tf.anchor_min = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ZERO);
    tf.anchor_max = vec2_create(UI_FLOAT_ONE, UI_FLOAT_ONE);
    tf.rect = (UiRect){ UI_FLOAT_ZERO, UI_FLOAT_ZERO, UI_FLOAT_ZERO, UI_FLOAT_ZERO };
    UiRect out_rect = {0};
    TEST_CHECK_OK(ctx, ui_layout_compute_rect(&tf, parent, &out_rect));
    TEST_CHECK_FLOAT_NEAR(ctx, out_rect.x, UI_FLOAT_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, out_rect.y, UI_FLOAT_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, out_rect.width, TEST_LAYOUT_PARENT_W, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, out_rect.height, TEST_LAYOUT_PARENT_H, MATH_EPSILON_F32);

    tf.anchor_min = vec2_create(UI_FLOAT_HALF, UI_FLOAT_HALF);
    tf.anchor_max = vec2_create(UI_FLOAT_HALF, UI_FLOAT_HALF);
    tf.pivot = vec2_create(UI_FLOAT_HALF, UI_FLOAT_HALF);
    tf.rect = (UiRect){ UI_FLOAT_ZERO, UI_FLOAT_ZERO, TEST_LAYOUT_WIDGET_W, TEST_LAYOUT_WIDGET_H };
    TEST_CHECK_OK(ctx, ui_layout_compute_rect(&tf, parent, &out_rect));
    TEST_CHECK_FLOAT_NEAR(ctx, out_rect.x, 300.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, out_rect.y, 250.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, out_rect.width, TEST_LAYOUT_WIDGET_W, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, out_rect.height, TEST_LAYOUT_WIDGET_H, MATH_EPSILON_F32);

    Vec2 inside_pt = vec2_create(350.0f, 280.0f);
    Vec2 outside_pt = vec2_create(100.0f, 100.0f);
    TEST_CHECK_TRUE(ctx, ui_layout_rect_contains_point(out_rect, inside_pt));
    TEST_CHECK_FALSE(ctx, ui_layout_rect_contains_point(out_rect, outside_pt));
}

static void test_ui_layout_flex_arrangement(TestCaseContext *ctx)
{
    UiRect container = { 10.0f, 20.0f, 500.0f, 300.0f };
    UiMargins pad = { TEST_LAYOUT_PADDING, TEST_LAYOUT_PADDING, TEST_LAYOUT_PADDING, TEST_LAYOUT_PADDING };
    UiRect children[TEST_LAYOUT_CHILD_COUNT] = {
        { 0.0f, 0.0f, 50.0f, 30.0f },
        { 0.0f, 0.0f, 50.0f, 30.0f },
        { 0.0f, 0.0f, 50.0f, 30.0f }
    };

    TEST_CHECK_OK(ctx, ui_layout_arrange_children(UI_LAYOUT_DIR_HORIZONTAL, container,
                                                  TEST_LAYOUT_SPACING, pad, children, TEST_LAYOUT_CHILD_COUNT));
    TEST_CHECK_FLOAT_NEAR(ctx, children[0].x, 15.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, children[1].x, 75.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, children[2].x, 135.0f, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, ui_layout_arrange_children(UI_LAYOUT_DIR_VERTICAL, container,
                                                  TEST_LAYOUT_SPACING, pad, children, TEST_LAYOUT_CHILD_COUNT));
    TEST_CHECK_FLOAT_NEAR(ctx, children[0].y, 25.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, children[1].y, 65.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, children[2].y, 105.0f, MATH_EPSILON_F32);

    TEST_CHECK_RESULT(ctx, ui_layout_compute_rect(NULL, container, &children[0]), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_layout_arrange_children(UI_LAYOUT_DIR_HORIZONTAL, container,
                                                      TEST_LAYOUT_SPACING, pad, NULL, TEST_LAYOUT_CHILD_COUNT),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc UI_LAYOUT_CASES[] = {
    { TEST_UI_LAYOUT_CASE_ANCHORS, test_ui_layout_anchors_and_pivot },
    { TEST_UI_LAYOUT_CASE_FLEX, test_ui_layout_flex_arrangement }
};

void test_ui_layout_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_UI_LAYOUT_SUITE,
        .cases = UI_LAYOUT_CASES,
        .case_count = sizeof(UI_LAYOUT_CASES) / sizeof(UI_LAYOUT_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
