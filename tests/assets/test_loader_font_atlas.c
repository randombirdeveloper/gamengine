#include "assets/test_loader_font_atlas.h"
#include <stddef.h>
#include <string.h>
#include "assets/loader_font_atlas.h"
#include "assets/test_loader_font_atlas_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_loader_font_atlas_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    size_t glyph_bytes = (size_t)TEST_FONT_GLYPH_COUNT * sizeof(GlyphMetric);
    size_t total_bytes = FONT_HEADER_SIZE + glyph_bytes + (size_t)TEST_FONT_PIXEL_BYTES;

    uint8_t buffer[256];
    memset(buffer, (int)FONT_INDEX_ZERO, sizeof(buffer));

    uint32_t magic = FONT_HEADER_MAGIC;
    uint32_t w = TEST_FONT_ATLAS_W;
    uint32_t h = TEST_FONT_ATLAS_H;
    float font_size = TEST_FONT_SIZE;
    uint32_t glyph_count = TEST_FONT_GLYPH_COUNT;

    memcpy(&buffer[FONT_OFFSET_MAGIC], &magic, sizeof(uint32_t));
    memcpy(&buffer[FONT_OFFSET_WIDTH], &w, sizeof(uint32_t));
    memcpy(&buffer[FONT_OFFSET_HEIGHT], &h, sizeof(uint32_t));
    memcpy(&buffer[FONT_OFFSET_SIZE], &font_size, sizeof(float));
    memcpy(&buffer[FONT_OFFSET_COUNT], &glyph_count, sizeof(uint32_t));

    GlyphMetric glyph_a = {0};
    glyph_a.codepoint = TEST_GLYPH_A_CODE;
    glyph_a.width = TEST_FONT_SIZE;

    GlyphMetric glyph_b = {0};
    glyph_b.codepoint = TEST_GLYPH_B_CODE;
    glyph_b.width = TEST_FONT_SIZE;

    memcpy(&buffer[FONT_HEADER_SIZE], &glyph_a, sizeof(GlyphMetric));
    memcpy(&buffer[FONT_HEADER_SIZE + sizeof(GlyphMetric)], &glyph_b, sizeof(GlyphMetric));

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_font_atlas_load(tracked, buffer, total_bytes, &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetFontAtlas *font = (AssetFontAtlas *)asset_data;
    TEST_CHECK_U32_EQ(ctx, font->atlas_width, TEST_FONT_ATLAS_W);
    TEST_CHECK_U32_EQ(ctx, font->atlas_height, TEST_FONT_ATLAS_H);
    TEST_CHECK_U32_EQ(ctx, font->glyph_count, TEST_FONT_GLYPH_COUNT);

    GlyphMetric found = {0};
    TEST_CHECK_OK(ctx, asset_font_atlas_find_glyph(font, TEST_GLYPH_A_CODE, &found));
    TEST_CHECK_U32_EQ(ctx, found.codepoint, TEST_GLYPH_A_CODE);

    TEST_CHECK_OK(ctx, asset_font_atlas_find_glyph(font, TEST_GLYPH_B_CODE, &found));
    TEST_CHECK_U32_EQ(ctx, found.codepoint, TEST_GLYPH_B_CODE);

    TEST_CHECK_RESULT(ctx, asset_font_atlas_find_glyph(font, TEST_GLYPH_UNKNOWN_CODE, &found), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_OK(ctx, loader_font_atlas_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_font_atlas_corrupt_and_guards(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_font_atlas_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_FONT_ATLAS);
    TEST_CHECK_TRUE(ctx, loader_font_atlas_can_hot_reload());

    uint8_t buffer[64];
    memset(buffer, (int)FONT_INDEX_ZERO, sizeof(buffer));

    uint32_t bad_magic = TEST_FONT_CORRUPT_MAGIC;
    memcpy(&buffer[FONT_OFFSET_MAGIC], &bad_magic, sizeof(uint32_t));

    void *dummy = NULL;
    TEST_CHECK_RESULT(ctx, loader_font_atlas_load(tracked, buffer, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(ctx, loader_font_atlas_load(tracked, buffer, FONT_OFFSET_WIDTH, &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(ctx, loader_font_atlas_load(NULL, buffer, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_font_atlas_load(tracked, NULL, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_font_atlas_load(tracked, buffer, sizeof(buffer), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_font_atlas_unload(NULL, dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_font_atlas_unload(tracked, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_font_atlas_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    GlyphMetric gm;
    TEST_CHECK_RESULT(ctx, asset_font_atlas_find_glyph(NULL, TEST_GLYPH_A_CODE, &gm), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_font_atlas_validation(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    size_t glyph_bytes = (size_t)TEST_FONT_GLYPH_COUNT * sizeof(GlyphMetric);
    size_t total_bytes = FONT_HEADER_SIZE + glyph_bytes + (size_t)TEST_FONT_PIXEL_BYTES;

    uint8_t buffer[256];
    memset(buffer, (int)FONT_INDEX_ZERO, sizeof(buffer));

    uint32_t magic = FONT_HEADER_MAGIC;
    uint32_t w = TEST_FONT_ATLAS_W;
    uint32_t h = TEST_FONT_ATLAS_H;
    float font_size = TEST_FONT_SIZE;
    uint32_t glyph_count = TEST_FONT_GLYPH_COUNT;

    memcpy(&buffer[FONT_OFFSET_MAGIC], &magic, sizeof(uint32_t));
    memcpy(&buffer[FONT_OFFSET_WIDTH], &w, sizeof(uint32_t));
    memcpy(&buffer[FONT_OFFSET_HEIGHT], &h, sizeof(uint32_t));
    memcpy(&buffer[FONT_OFFSET_SIZE], &font_size, sizeof(float));
    memcpy(&buffer[FONT_OFFSET_COUNT], &glyph_count, sizeof(uint32_t));

    GlyphMetric glyph_dup1 = {0};
    glyph_dup1.codepoint = TEST_GLYPH_A_CODE;
    GlyphMetric glyph_dup2 = {0};
    glyph_dup2.codepoint = TEST_GLYPH_A_CODE;

    memcpy(&buffer[FONT_HEADER_SIZE], &glyph_dup1, sizeof(GlyphMetric));
    memcpy(&buffer[FONT_HEADER_SIZE + sizeof(GlyphMetric)], &glyph_dup2, sizeof(GlyphMetric));

    void *dummy = NULL;
    TEST_CHECK_RESULT(ctx, loader_font_atlas_load(tracked, buffer, total_bytes, &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    glyph_dup2.codepoint = TEST_GLYPH_B_CODE;
    glyph_dup2.uv_max_x = 2.0f;
    memcpy(&buffer[FONT_HEADER_SIZE + sizeof(GlyphMetric)], &glyph_dup2, sizeof(GlyphMetric));
    TEST_CHECK_RESULT(ctx, loader_font_atlas_load(tracked, buffer, total_bytes, &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    glyph_dup2.uv_max_x = 0.5f;
    glyph_dup2.width = -1.0f;
    memcpy(&buffer[FONT_HEADER_SIZE + sizeof(GlyphMetric)], &glyph_dup2, sizeof(GlyphMetric));
    TEST_CHECK_RESULT(ctx, loader_font_atlas_load(tracked, buffer, total_bytes, &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc LOADER_FONT_CASES[] = {
    { TEST_LOADER_FONT_CASE_NOMINAL, test_loader_font_atlas_nominal_and_leak },
    { TEST_LOADER_FONT_CASE_GUARDS, test_loader_font_atlas_corrupt_and_guards },
    { TEST_LOADER_FONT_CASE_VALIDATION, test_loader_font_atlas_validation }
};

void test_loader_font_atlas_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_FONT_SUITE_NAME;
    suite.cases = LOADER_FONT_CASES;
    suite.case_count = sizeof(LOADER_FONT_CASES) / sizeof(LOADER_FONT_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
