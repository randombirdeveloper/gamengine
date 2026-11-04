#include "ui/test_ui_widget_tree.h"
#include <string.h>
#include "assets/asset_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "ui/test_ui_widget_tree_defs.h"
#include "ui/ui_layout.h"
#include "ui/ui_widget_tree.h"

static void test_ui_widget_tree_creation_and_hierarchy(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, tracked, NULL));

    UiTransform root_tf = {0};
    TEST_CHECK_OK(ctx, ui_layout_transform_default(&root_tf));
    root_tf.rect = (UiRect){ 0.0f, 0.0f, TEST_TREE_PANEL_W, TEST_TREE_PANEL_H };

    uint32_t root_idx = 0U;
    Vec4 col = vec4_create(1.0f, 0.0f, 0.0f, 1.0f);
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &root_tf, col, &root_idx));
    TEST_CHECK_U32_EQ(ctx, root_idx, 0U);

    UiTransform child_tf = {0};
    TEST_CHECK_OK(ctx, ui_layout_transform_default(&child_tf));
    child_tf.rect = (UiRect){ 10.0f, 10.0f, 100.0f, 50.0f };

    uint32_t child_idx = 0U;
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, root_idx, &child_tf, col, &child_idx));
    TEST_CHECK_U32_EQ(ctx, child_idx, 1U);

    const UiWidget *root_w = NULL;
    TEST_CHECK_OK(ctx, ui_widget_tree_get(&tree, root_idx, &root_w));
    TEST_CHECK_U32_EQ(ctx, root_w->child_count, 1U);
    TEST_CHECK_U32_EQ(ctx, root_w->children[0], child_idx);

    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_ui_widget_tree_layout_and_hit_test(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, tracked, NULL));

    UiTransform root_tf = {0};
    TEST_CHECK_OK(ctx, ui_layout_transform_default(&root_tf));
    root_tf.rect = (UiRect){ 0.0f, 0.0f, TEST_TREE_PANEL_W, TEST_TREE_PANEL_H };

    uint32_t root_idx = 0U;
    Vec4 col = vec4_create(1.0f, 1.0f, 1.0f, 1.0f);
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &root_tf, col, &root_idx));

    UiNineSlice slice = { 4.0f, 4.0f, 4.0f, 4.0f };
    RhiTextureHandle dummy_tex = { .slot_index = 1U, .generation = 1U };
    uint32_t slice_idx = 0U;
    TEST_CHECK_OK(ctx, ui_widget_tree_create_nine_slice(&tree, root_idx, &root_tf, dummy_tex, slice, col, &slice_idx));

    TEST_CHECK_OK(ctx, ui_widget_tree_update_layout(&tree, TEST_TREE_CANVAS_W, TEST_TREE_CANVAS_H));

    uint32_t hit_idx = 0U;
    Vec2 hit_pt = vec2_create(TEST_TREE_HIT_X, TEST_TREE_HIT_Y);
    TEST_CHECK_OK(ctx, ui_widget_tree_find_at_point(&tree, hit_pt, &hit_idx));
    TEST_CHECK_U32_EQ(ctx, hit_idx, slice_idx);

    Vec2 miss_pt = vec2_create(TEST_TREE_MISS_X, TEST_TREE_MISS_Y);
    TEST_CHECK_RESULT(ctx, ui_widget_tree_find_at_point(&tree, miss_pt, &hit_idx), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_ui_widget_tree_text_scale(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, tracked, NULL));

    UiTransform tf = {0};
    uint32_t tidx = 0U;
    TEST_CHECK_RESULT(ctx, ui_widget_tree_set_text_scale(NULL, 0U, TEST_TREE_SCALE_VAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_widget_tree_set_text_scale(&tree, 0U, TEST_TREE_SCALE_VAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &tf, vec4_create(1.0f, 1.0f, 1.0f, 1.0f), &tidx));
    TEST_CHECK_RESULT(ctx, ui_widget_tree_set_text_scale(&tree, tidx, TEST_TREE_SCALE_VAL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_widget_tree_set_text_scale(&tree, tidx, TEST_TREE_INVALID_SCALE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    tree.widgets[tidx].type = UI_WIDGET_TYPE_TEXT;
    TEST_CHECK_OK(ctx, ui_widget_tree_set_text_scale(&tree, tidx, TEST_TREE_SCALE_VAL));
    TEST_CHECK_TRUE(ctx, tree.widgets[tidx].text_scale == TEST_TREE_SCALE_VAL);

    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_ui_widget_tree_clear_and_cache(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, tracked, NULL));

    ui_widget_tree_set_font_cache(&tree, NULL);
    UiTransform tf = {0};
    uint32_t tidx = 0U;
    TEST_CHECK_OK(ctx, ui_widget_tree_create_panel(&tree, UI_WIDGET_INVALID_INDEX, &tf, vec4_create(1.0f, 1.0f, 1.0f, 1.0f), &tidx));
    TEST_CHECK_U32_EQ(ctx, tree.widget_count, 1U);

    ui_widget_tree_clear(&tree);
    TEST_CHECK_U32_EQ(ctx, tree.widget_count, 0U);
    TEST_CHECK_U32_EQ(ctx, tree.text_quads_count, 0U);

    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc UI_TREE_CASES[] = {
    { TEST_UI_TREE_CASE_HIERARCHY, test_ui_widget_tree_creation_and_hierarchy },
    { TEST_UI_TREE_CASE_LAYOUT, test_ui_widget_tree_layout_and_hit_test },
    { TEST_UI_TREE_CASE_SCALE, test_ui_widget_tree_text_scale },
    { TEST_UI_TREE_CASE_CLEAR, test_ui_widget_tree_clear_and_cache }
};

void test_ui_widget_tree_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_UI_TREE_SUITE,
        .cases = UI_TREE_CASES,
        .case_count = sizeof(UI_TREE_CASES) / sizeof(UI_TREE_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
