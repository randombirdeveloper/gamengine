#include "ui/test_ui_text_shaper.h"
#include <string.h>
#include "assets/asset_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "ui/test_ui_text_shaper_defs.h"
#include "ui/ui_font_cache.h"
#include "ui/ui_text_shaper.h"

static void init_mock_font(AssetFontAtlas *font, GlyphMetric *metrics)
{
    uint32_t codepoints[TEST_GLYPH_COUNT] = {
        TEST_CODEPOINT_A, TEST_CODEPOINT_B, TEST_CODEPOINT_C,
        TEST_CODEPOINT_TURKISH_C, TEST_CODEPOINT_TURKISH_G, TEST_CODEPOINT_TURKISH_I,
        UI_SPACE_CODEPOINT, 68U, 69U, 70U
    };
    for (uint32_t i = UI_U32_ZERO; i < TEST_GLYPH_COUNT; ++i) {
        metrics[i].codepoint = codepoints[i];
        metrics[i].width = (codepoints[i] == UI_SPACE_CODEPOINT) ? UI_FLOAT_ZERO : TEST_GLYPH_W;
        metrics[i].height = (codepoints[i] == UI_SPACE_CODEPOINT) ? UI_FLOAT_ZERO : TEST_GLYPH_H;
        metrics[i].bearing_x = UI_FLOAT_ZERO;
        metrics[i].bearing_y = TEST_GLYPH_H;
        metrics[i].advance_x = TEST_GLYPH_ADVANCE;
        metrics[i].uv_min_x = UI_FLOAT_ZERO;
        metrics[i].uv_min_y = UI_FLOAT_ZERO;
        metrics[i].uv_max_x = UI_FLOAT_ONE;
        metrics[i].uv_max_y = UI_FLOAT_ONE;
    }
    font->atlas_width = TEST_FONT_ATLAS_W;
    font->atlas_height = TEST_FONT_ATLAS_H;
    font->font_size = TEST_FONT_SIZE;
    font->glyph_count = TEST_GLYPH_COUNT;
    font->glyphs = metrics;
    font->atlas_pixels = NULL;
    font->atlas_pixel_bytes = SIZE_ZERO;
}

static void test_ui_text_shaper_nominal_and_turkish(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_GLYPH_COUNT];
    init_mock_font(&font, metrics);

    Vec4 color = vec4_create(UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE);
    UiShapedText shaped = {0};

    StringView text_ascii = string_view_from_parts("ABC", 3U);
    TEST_CHECK_OK(ctx, ui_text_shaper_shape(tracked, &font, text_ascii, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT, color, &shaped));
    TEST_CHECK_U32_EQ(ctx, shaped.quad_count, 3U);
    TEST_CHECK_FLOAT_NEAR(ctx, shaped.bounds_width, 30.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, shaped.bounds_height, TEST_FONT_SIZE, MATH_EPSILON_F32);
    TEST_CHECK_OK(ctx, ui_text_shaper_free(tracked, &shaped));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);

    const char turkish_str[] = "\xc3\xa7\xc4\xb1\xc4\x9f";
    StringView text_turkish = string_view_from_parts(turkish_str, strlen(turkish_str));
    TEST_CHECK_OK(ctx, ui_text_shaper_shape(tracked, &font, text_turkish, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT, color, &shaped));
    TEST_CHECK_U32_EQ(ctx, shaped.quad_count, 3U);
    TEST_CHECK_OK(ctx, ui_text_shaper_free(tracked, &shaped));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_ui_text_shaper_wrapping_and_alignment(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_GLYPH_COUNT];
    init_mock_font(&font, metrics);

    Vec4 color = vec4_create(UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE);
    UiShapedText shaped = {0};

    StringView text_wrap = string_view_from_parts("ABC DEF", 7U);
    TEST_CHECK_OK(ctx, ui_text_shaper_shape(tracked, &font, text_wrap, TEST_WRAP_MAX_W, UI_TEXT_ALIGN_CENTER, color, &shaped));
    TEST_CHECK_U32_EQ(ctx, shaped.line_count, 2U);

    float mw = UI_FLOAT_ZERO;
    float mh = UI_FLOAT_ZERO;
    TEST_CHECK_OK(ctx, ui_text_shaper_measure(&font, text_wrap, TEST_WRAP_MAX_W, &mw, &mh));
    TEST_CHECK_TRUE(ctx, mw > UI_FLOAT_ZERO);
    TEST_CHECK_FLOAT_NEAR(ctx, mh, TEST_FONT_SIZE * 2.0f, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, shaped.bounds_width, mw, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, shaped.bounds_height, mh, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, ui_text_shaper_free(tracked, &shaped));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);

    TEST_CHECK_RESULT(ctx, ui_text_shaper_shape(NULL, &font, text_wrap, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT, color, &shaped),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_text_shaper_measure(NULL, text_wrap, UI_FLOAT_ZERO, &mw, &mh),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_ui_text_shaper_buffer_and_long_tokens(TestCaseContext *ctx)
{
    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_GLYPH_COUNT];
    init_mock_font(&font, metrics);

    Vec4 color = vec4_create(UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE);
    UiTextQuad quads[16];
    memset(quads, 0, sizeof(quads));
    UiShapedText shaped = {0};

    StringView long_token = string_view_from_parts("ABCDEF", 6U);
    TEST_CHECK_OK(ctx, ui_text_shaper_shape_into_buffer(
        &font, long_token, TEST_LONG_TOKEN_MAX_W, UI_TEXT_ALIGN_LEFT, color, quads, 16U, &shaped));
    TEST_CHECK_U32_EQ(ctx, shaped.quad_count, 6U);
    TEST_CHECK_U32_EQ(ctx, shaped.line_count, 3U);

    StringView empty_text = string_view_from_parts("", 0U);
    TEST_CHECK_OK(ctx, ui_text_shaper_shape_into_buffer(
        &font, empty_text, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT, color, quads, 16U, &shaped));
    TEST_CHECK_U32_EQ(ctx, shaped.quad_count, 0U);

    TEST_CHECK_RESULT(ctx, ui_text_shaper_shape_into_buffer(
        NULL, long_token, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT, color, quads, 16U, &shaped),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_text_shaper_shape_into_buffer(
        &font, long_token, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT, color, quads, 16U, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_ui_text_shaper_cached(TestCaseContext *ctx)
{
    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_GLYPH_COUNT];
    init_mock_font(&font, metrics);
    UiFontCache cache = {0};
    TEST_CHECK_OK(ctx, ui_font_cache_init(
        &cache, &font, TEST_FONT_CACHE_GENERATION, TEST_FONT_LOCALE_GENERATION));

    Vec4 color = vec4_create(UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE, UI_FLOAT_ONE);
    UiTextQuad quads[16];
    memset(quads, 0, sizeof(quads));
    UiShapedText shaped = {0};

    StringView text = string_view_from_parts("ABC", 3U);
    TEST_CHECK_OK(ctx, ui_text_shaper_shape_cached(
        &font, &cache, text, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT, color, quads, 16U, &shaped));
    TEST_CHECK_U32_EQ(ctx, shaped.quad_count, 3U);
    TEST_CHECK_FALSE(ctx, shaped.is_owned);

    AssetFontAtlas alternate_font = {0};
    GlyphMetric alternate_metrics[TEST_GLYPH_COUNT];
    init_mock_font(&alternate_font, alternate_metrics);
    alternate_metrics[0].uv_min_x = TEST_FONT_ALT_UV_MIN_X;
    StringView alternate_text = string_view_from_parts("A", 1U);
    TEST_CHECK_OK(ctx, ui_text_shaper_shape_cached(
        &alternate_font, &cache, alternate_text, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT,
        color, quads, 16U, &shaped));
    TEST_CHECK_FLOAT_NEAR(
        ctx, quads[0].vertices[UI_CORNER_0].uv.x, TEST_FONT_ALT_UV_MIN_X, MATH_EPSILON_F32);

    TEST_CHECK_RESULT(ctx, ui_text_shaper_shape_cached(
        &font, &cache, text, UI_FLOAT_ZERO, UI_TEXT_ALIGN_LEFT, color,
        quads, TEST_SHAPER_SMALL_CAPACITY, &shaped), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static const TestCaseDesc UI_SHAPER_CASES[] = {
    { TEST_UI_SHAPER_CASE_NOMINAL, test_ui_text_shaper_nominal_and_turkish },
    { TEST_UI_SHAPER_CASE_WRAPPING, test_ui_text_shaper_wrapping_and_alignment },
    { TEST_UI_SHAPER_CASE_BUFFER, test_ui_text_shaper_buffer_and_long_tokens },
    { TEST_UI_SHAPER_CASE_CACHED, test_ui_text_shaper_cached }
};

void test_ui_text_shaper_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_UI_SHAPER_SUITE,
        .cases = UI_SHAPER_CASES,
        .case_count = sizeof(UI_SHAPER_CASES) / sizeof(UI_SHAPER_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
