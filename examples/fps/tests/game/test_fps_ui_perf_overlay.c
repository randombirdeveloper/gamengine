#include "game/test_fps_ui_perf_overlay.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_ui_perf_overlay.h"
#include "game/test_fps_ui_perf_overlay_defs.h"

static void test_perf_init_and_update(TestCaseContext *ctx)
{
    FpsUiPerfOverlay overlay = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_perf_overlay_init(NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_perf_overlay_update(NULL, TEST_PERF_TEST_DT)));
    TEST_CHECK_OK(ctx, fps_ui_perf_overlay_init(&overlay));

    for (uint32_t i = U32_ZERO; i < 20U; i += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_ui_perf_overlay_update(&overlay, TEST_PERF_TEST_DT));
    }
    TEST_CHECK_TRUE(ctx, overlay.fps > FLOAT_ZERO);
    TEST_CHECK_TRUE(ctx, overlay.frame_time_ms > FLOAT_ZERO);
    TEST_CHECK_TRUE(ctx, strlen(overlay.text_buffer) > SIZE_ZERO);
}

static void test_perf_build_widgets(TestCaseContext *ctx)
{
    FpsUiPerfOverlay overlay = {0};
    TEST_CHECK_OK(ctx, fps_ui_perf_overlay_init(&overlay));
    for (uint32_t i = U32_ZERO; i < 20U; i += U32_ONE) {
        TEST_CHECK_OK(ctx, fps_ui_perf_overlay_update(&overlay, TEST_PERF_TEST_DT));
    }

    UiWidgetTree tree = {0};
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, ctx->allocator, NULL));

    RhiTextureHandle white = { .slot_index = U32_ONE, .generation = U32_ONE };
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_perf_overlay_build_widgets(NULL, &tree, NULL, white, white, TEST_PERF_TEXT_SCALE, TEST_PERF_CANVAS_WIDTH)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_ui_perf_overlay_build_widgets(&overlay, NULL, NULL, white, white, TEST_PERF_TEXT_SCALE, TEST_PERF_CANVAS_WIDTH)));
    TEST_CHECK_OK(ctx, fps_ui_perf_overlay_build_widgets(&overlay, &tree, NULL, white, white, TEST_PERF_TEXT_SCALE, TEST_PERF_CANVAS_WIDTH));
    TEST_CHECK_TRUE(ctx, tree.widget_count > U32_ZERO);

    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
}

void test_fps_ui_perf_overlay_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_UI_PERF_OVERLAY_CASE_INIT, test_perf_init_and_update },
        { TEST_FPS_UI_PERF_OVERLAY_CASE_BUILD, test_perf_build_widgets }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_UI_PERF_OVERLAY_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
