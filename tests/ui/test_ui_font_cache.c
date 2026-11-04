#include "ui/test_ui_font_cache.h"
#include <string.h>
#include "assets/asset_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ui/test_ui_font_cache_defs.h"
#include "ui/ui_font_cache.h"

static void init_mock_atlas(AssetFontAtlas *font, GlyphMetric *metrics)
{
    uint32_t codepoints[TEST_FONT_CACHE_GLYPH_COUNT] = {
        65U, 66U, 67U, TEST_CODEPOINT_ASCII_X,
        UI_CODEPOINT_TURKISH_UPPER_C, UI_CODEPOINT_TURKISH_LOWER_C,
        UI_CODEPOINT_TURKISH_UPPER_G, UI_CODEPOINT_TURKISH_UPPER_I,
        UI_CODEPOINT_TURKISH_LOWER_I, UI_CODEPOINT_TURKISH_UPPER_S
    };
    for (uint32_t i = 0U; i < TEST_FONT_CACHE_GLYPH_COUNT; ++i) {
        metrics[i] = (GlyphMetric){
            .codepoint = codepoints[i],
            .uv_min_x = 0.0f, .uv_min_y = 0.0f,
            .uv_max_x = 0.5f, .uv_max_y = 0.5f,
            .width = TEST_FONT_CACHE_W,
            .height = TEST_FONT_CACHE_H,
            .bearing_x = 1.0f,
            .bearing_y = TEST_FONT_CACHE_H,
            .advance_x = TEST_FONT_CACHE_ADVANCE
        };
    }
    font->atlas_width = TEST_FONT_CACHE_ATLAS_W;
    font->atlas_height = TEST_FONT_CACHE_ATLAS_H;
    font->font_size = TEST_FONT_CACHE_SIZE;
    font->glyph_count = TEST_FONT_CACHE_GLYPH_COUNT;
    font->glyphs = metrics;
    font->atlas_pixels = NULL;
    font->atlas_pixel_bytes = 0U;
}

static void test_ui_font_cache_nominal(TestCaseContext *ctx)
{
    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_FONT_CACHE_GLYPH_COUNT];
    init_mock_atlas(&font, metrics);

    UiFontCache cache = {0};
    TEST_CHECK_OK(ctx, ui_font_cache_init(&cache, &font, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_1));
    TEST_CHECK_FALSE(ctx, ui_font_cache_is_stale(&cache, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_1));

    GlyphMetric found = {0};
    TEST_CHECK_OK(ctx, ui_font_cache_find_glyph(&cache, 65U, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_1, &found));
    TEST_CHECK_U32_EQ(ctx, found.codepoint, 65U);
    TEST_CHECK_FLOAT_NEAR(ctx, found.advance_x, TEST_FONT_CACHE_ADVANCE, 0.001f);

    TEST_CHECK_OK(ctx, ui_font_cache_find_glyph(&cache, UI_CODEPOINT_TURKISH_UPPER_G, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_1, &found));
    TEST_CHECK_U32_EQ(ctx, found.codepoint, UI_CODEPOINT_TURKISH_UPPER_G);

    TEST_CHECK_OK(ctx, ui_font_cache_find_glyph(&cache, UI_CODEPOINT_TURKISH_LOWER_I, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_1, &found));
    TEST_CHECK_U32_EQ(ctx, found.codepoint, UI_CODEPOINT_TURKISH_LOWER_I);

    TEST_CHECK_RESULT(ctx, ui_font_cache_find_glyph(&cache, TEST_CODEPOINT_MISSING, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_1, &found),
        ENGINE_RESULT_ERR_NOT_FOUND);
}

static void test_ui_font_cache_generation(TestCaseContext *ctx)
{
    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_FONT_CACHE_GLYPH_COUNT];
    init_mock_atlas(&font, metrics);

    UiFontCache cache = {0};
    TEST_CHECK_OK(ctx, ui_font_cache_init(&cache, &font, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_1));

    TEST_CHECK_TRUE(ctx, ui_font_cache_is_stale(&cache, TEST_FONT_CACHE_GEN_2, TEST_LOCALE_CACHE_GEN_1));
    TEST_CHECK_TRUE(ctx, ui_font_cache_is_stale(&cache, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_2));

    GlyphMetric found = {0};
    TEST_CHECK_RESULT(ctx, ui_font_cache_find_glyph(&cache, 65U, TEST_FONT_CACHE_GEN_2, TEST_LOCALE_CACHE_GEN_1, &found),
        ENGINE_RESULT_ERR_STALE_HANDLE);
    TEST_CHECK_RESULT(ctx, ui_font_cache_find_glyph(&cache, 65U, TEST_FONT_CACHE_GEN_1, TEST_LOCALE_CACHE_GEN_2, &found),
        ENGINE_RESULT_ERR_STALE_HANDLE);

    TEST_CHECK_OK(ctx, ui_font_cache_update_generation(&cache, &font, TEST_FONT_CACHE_GEN_2, TEST_LOCALE_CACHE_GEN_2));
    TEST_CHECK_FALSE(ctx, ui_font_cache_is_stale(&cache, TEST_FONT_CACHE_GEN_2, TEST_LOCALE_CACHE_GEN_2));
    TEST_CHECK_OK(ctx, ui_font_cache_find_glyph(&cache, 65U, TEST_FONT_CACHE_GEN_2, TEST_LOCALE_CACHE_GEN_2, &found));
    TEST_CHECK_U32_EQ(ctx, found.codepoint, 65U);
}

static void test_ui_font_cache_guards(TestCaseContext *ctx)
{
    AssetFontAtlas font = {0};
    GlyphMetric metrics[TEST_FONT_CACHE_GLYPH_COUNT];
    init_mock_atlas(&font, metrics);

    UiFontCache cache = {0};
    GlyphMetric found = {0};

    TEST_CHECK_RESULT(ctx, ui_font_cache_init(NULL, &font, 1U, 1U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_font_cache_init(&cache, NULL, 1U, 1U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_font_cache_update_generation(NULL, &font, 1U, 1U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_font_cache_update_generation(&cache, NULL, 1U, 1U), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_TRUE(ctx, ui_font_cache_is_stale(NULL, 1U, 1U));
    TEST_CHECK_TRUE(ctx, ui_font_cache_is_stale(&cache, 1U, 1U));

    TEST_CHECK_RESULT(ctx, ui_font_cache_find_glyph(NULL, 65U, 1U, 1U, &found), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_font_cache_find_glyph(&cache, 65U, 1U, 1U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, ui_font_cache_find_glyph(&cache, 65U, 1U, 1U, &found), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc UI_FONT_CACHE_CASES[] = {
    { TEST_UI_FONT_CACHE_CASE_NOMINAL, test_ui_font_cache_nominal },
    { TEST_UI_FONT_CACHE_CASE_GENERATION, test_ui_font_cache_generation },
    { TEST_UI_FONT_CACHE_CASE_GUARDS, test_ui_font_cache_guards }
};

void test_ui_font_cache_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_UI_FONT_CACHE_SUITE,
        .cases = UI_FONT_CACHE_CASES,
        .case_count = sizeof(UI_FONT_CACHE_CASES) / sizeof(UI_FONT_CACHE_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
