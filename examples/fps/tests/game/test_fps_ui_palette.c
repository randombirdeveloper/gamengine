#include "game/test_fps_ui_palette.h"
#include "config/config_parser.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_ui_palette.h"
#include "game/test_fps_ui_palette_defs.h"

static void test_palette(TestCaseContext *ctx)
{
    FpsUiPalette palette = CORE_ZERO_INIT;
    TEST_CHECK_RESULT(ctx, fps_ui_palette_default(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_ui_palette_default(&palette));
    ConfigStore *store = NULL;
    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));
    TEST_CHECK_RESULT(ctx, fps_ui_palette_load(NULL, &palette), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_palette_load(store, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_ui_palette_load(store, &palette));
    TEST_CHECK_OK(ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_PALETTE_PARTIAL)));
    TEST_CHECK_RESULT(ctx, fps_ui_palette_load(store, &palette), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_TRUE(ctx, palette.accent.x == FPS_PALETTE_ACCENT.x);
    TEST_CHECK_OK(ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_PALETTE_INVALID)));
    TEST_CHECK_RESULT(ctx, fps_ui_palette_load(store, &palette), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_OK(ctx, config_parser_parse_text(store, string_view_from_cstr(TEST_PALETTE_VALID)));
    TEST_CHECK_OK(ctx, fps_ui_palette_load(store, &palette));
    TEST_CHECK_TRUE(ctx, palette.background.x == FPS_PALETTE_BACKGROUND.x);
    TEST_CHECK_OK(ctx, config_store_destroy(store));
}

void test_fps_ui_palette_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_PALETTE_CASE, test_palette}};
    TestSuiteDesc suite = {TEST_PALETTE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
