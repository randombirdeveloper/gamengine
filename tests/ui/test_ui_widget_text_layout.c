#include "ui/test_ui_widget_text_layout.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ui/test_ui_widget_text_layout_defs.h"
#include "ui/ui_widget_text_layout.h"
#include "ui/ui_widget_tree.h"

static void init_fixture(
    UiWidgetTree *tree, UiWidget *widget, AssetFontAtlas *font,
    GlyphMetric *metric, UiTextQuad *quad, uint32_t capacity)
{
    *metric = (GlyphMetric){
        .codepoint = TEST_UI_WIDGET_TEXT_CODEPOINT,
        .uv_max_x = UI_FLOAT_ONE,
        .uv_max_y = UI_FLOAT_ONE,
        .width = TEST_UI_WIDGET_TEXT_GLYPH_WIDTH,
        .height = TEST_UI_WIDGET_TEXT_GLYPH_HEIGHT,
        .bearing_y = TEST_UI_WIDGET_TEXT_GLYPH_HEIGHT,
        .advance_x = TEST_UI_WIDGET_TEXT_ADVANCE
    };
    *font = (AssetFontAtlas){
        .font_size = TEST_UI_WIDGET_TEXT_FONT_SIZE,
        .glyph_count = TEST_UI_WIDGET_TEXT_CAPACITY,
        .glyphs = metric
    };
    *tree = (UiWidgetTree){
        .text_quads = quad,
        .text_quads_capacity = capacity
    };
    *widget = (UiWidget){
        .type = UI_WIDGET_TYPE_TEXT,
        .dirty = true,
        .font = font,
        .has_direct_text = true,
        .text_scale = UI_FLOAT_ONE,
        .color = { UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE }
    };
    memcpy(
        widget->direct_text, TEST_UI_WIDGET_TEXT_STRING,
        sizeof(TEST_UI_WIDGET_TEXT_STRING));
}

static void test_nominal(TestCaseContext *ctx)
{
    UiWidgetTree tree = {0};
    UiWidget widget = {0};
    AssetFontAtlas font = {0};
    GlyphMetric metric = {0};
    UiTextQuad quad = {0};
    init_fixture(
        &tree, &widget, &font, &metric, &quad,
        TEST_UI_WIDGET_TEXT_CAPACITY);
    TEST_CHECK_OK(ctx, ui_widget_text_layout_reshape(&tree, &widget));
    TEST_CHECK_U32_EQ(ctx, tree.text_quads_count, TEST_UI_WIDGET_TEXT_CAPACITY);
    TEST_CHECK_U32_EQ(ctx, widget.shaped.quad_count, TEST_UI_WIDGET_TEXT_CAPACITY);
    TEST_CHECK_FALSE(ctx, widget.dirty);
}

static void test_capacity(TestCaseContext *ctx)
{
    UiWidgetTree tree = {0};
    UiWidget widget = {0};
    AssetFontAtlas font = {0};
    GlyphMetric metric = {0};
    UiTextQuad quad = {0};
    init_fixture(&tree, &widget, &font, &metric, &quad, UI_U32_ZERO);
    TEST_CHECK_RESULT(
        ctx, ui_widget_text_layout_reshape(&tree, &widget),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_TRUE(ctx, widget.dirty);
}

static void test_guards(TestCaseContext *ctx)
{
    UiWidgetTree tree = {0};
    UiWidget widget = {0};
    TEST_CHECK_RESULT(
        ctx, ui_widget_text_layout_reshape(NULL, &widget),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(
        ctx, ui_widget_text_layout_reshape(&tree, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc CASES[] = {
    { TEST_UI_WIDGET_TEXT_LAYOUT_CASE_NOMINAL, test_nominal },
    { TEST_UI_WIDGET_TEXT_LAYOUT_CASE_CAPACITY, test_capacity },
    { TEST_UI_WIDGET_TEXT_LAYOUT_CASE_GUARDS, test_guards }
};

void test_ui_widget_text_layout_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_UI_WIDGET_TEXT_LAYOUT_SUITE,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
