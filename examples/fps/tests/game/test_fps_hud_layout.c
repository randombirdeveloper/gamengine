#include "game/test_fps_hud_layout.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hud_layout.h"
#include "game/test_fps_hud_layout_defs.h"

static void test_layout_compact(TestCaseContext *ctx)
{
    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));

    FpsHudLayout layout = {0};
    TEST_CHECK_OK(ctx, fps_hud_layout_compute(&theme, TEST_FPS_LAYOUT_W_COMPACT, TEST_FPS_LAYOUT_H_COMPACT, &layout));
    TEST_CHECK_U32_EQ(ctx, layout.profile, FPS_UI_PROFILE_COMPACT);
    TEST_CHECK_OK(ctx, fps_hud_layout_validate_no_overlap(&layout, TEST_FPS_LAYOUT_W_COMPACT, TEST_FPS_LAYOUT_H_COMPACT));
}

static void test_layout_hd(TestCaseContext *ctx)
{
    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));

    FpsHudLayout layout = {0};
    TEST_CHECK_OK(ctx, fps_hud_layout_compute(&theme, TEST_FPS_LAYOUT_W_HD, TEST_FPS_LAYOUT_H_HD, &layout));
    TEST_CHECK_U32_EQ(ctx, layout.profile, FPS_UI_PROFILE_HD);
    TEST_CHECK_OK(ctx, fps_hud_layout_validate_no_overlap(&layout, TEST_FPS_LAYOUT_W_HD, TEST_FPS_LAYOUT_H_HD));
}

static void test_layout_fhd(TestCaseContext *ctx)
{
    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));

    FpsHudLayout layout = {0};
    TEST_CHECK_OK(ctx, fps_hud_layout_compute(&theme, TEST_FPS_LAYOUT_W_FHD, TEST_FPS_LAYOUT_H_FHD, &layout));
    TEST_CHECK_U32_EQ(ctx, layout.profile, FPS_UI_PROFILE_FHD);
    TEST_CHECK_OK(ctx, fps_hud_layout_validate_no_overlap(&layout, TEST_FPS_LAYOUT_W_FHD, TEST_FPS_LAYOUT_H_FHD));
}

static void test_layout_qhd(TestCaseContext *ctx)
{
    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));

    FpsHudLayout layout = {0};
    TEST_CHECK_OK(ctx, fps_hud_layout_compute(&theme, TEST_FPS_LAYOUT_W_QHD, TEST_FPS_LAYOUT_H_QHD, &layout));
    TEST_CHECK_U32_EQ(ctx, layout.profile, FPS_UI_PROFILE_QHD);
    TEST_CHECK_OK(ctx, fps_hud_layout_validate_no_overlap(&layout, TEST_FPS_LAYOUT_W_QHD, TEST_FPS_LAYOUT_H_QHD));
}

static void test_layout_odd_stride(TestCaseContext *ctx)
{
    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));

    FpsHudLayout layout = {0};
    TEST_CHECK_OK(ctx, fps_hud_layout_compute(&theme, TEST_FPS_LAYOUT_W_ODD, TEST_FPS_LAYOUT_H_ODD, &layout));
    TEST_CHECK_OK(ctx, fps_hud_layout_validate_no_overlap(&layout, TEST_FPS_LAYOUT_W_ODD, TEST_FPS_LAYOUT_H_ODD));
}

static void test_layout_overlap_checks(TestCaseContext *ctx)
{
    UiRect r1 = { 10.0f, 10.0f, 100.0f, 50.0f };
    UiRect r2 = { 50.0f, 30.0f, 100.0f, 50.0f };
    UiRect r3 = { 200.0f, 200.0f, 50.0f, 50.0f };

    TEST_CHECK_TRUE(ctx, fps_hud_rects_overlap(r1, r2));
    TEST_CHECK_FALSE(ctx, fps_hud_rects_overlap(r1, r3));

    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));

    FpsHudLayout layout = {0};
    TEST_CHECK_OK(ctx, fps_hud_layout_compute(&theme, TEST_FPS_LAYOUT_W_FHD, TEST_FPS_LAYOUT_H_FHD, &layout));

    layout.weapon_rect = layout.status_rect;
    TEST_CHECK_RESULT(ctx, fps_hud_layout_validate_no_overlap(&layout, TEST_FPS_LAYOUT_W_FHD, TEST_FPS_LAYOUT_H_FHD),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    TEST_CHECK_OK(ctx, fps_hud_layout_compute(&theme, TEST_FPS_LAYOUT_W_FHD, TEST_FPS_LAYOUT_H_FHD, &layout));
    layout.status_rect.x = -100.0f;
    TEST_CHECK_RESULT(ctx, fps_hud_layout_validate_no_overlap(&layout, TEST_FPS_LAYOUT_W_FHD, TEST_FPS_LAYOUT_H_FHD),
        ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static void test_layout_null_guards(TestCaseContext *ctx)
{
    FpsHudLayout layout = {0};
    TEST_CHECK_RESULT(ctx, fps_hud_layout_compute(NULL, 100.0f, 100.0f, &layout), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hud_layout_compute(NULL, 1920.0f, 1080.0f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hud_layout_validate_no_overlap(NULL, 1920.0f, 1080.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_hud_layout_validate_no_overlap(&layout, 0.0f, 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_layout_scale_matrix(TestCaseContext *ctx)
{
    static const float widths[TEST_FPS_LAYOUT_RES_COUNT] = {
        TEST_FPS_LAYOUT_W_COMPACT, TEST_FPS_LAYOUT_W_HD, TEST_FPS_LAYOUT_W_FHD, TEST_FPS_LAYOUT_W_QHD
    };
    static const float heights[TEST_FPS_LAYOUT_RES_COUNT] = {
        TEST_FPS_LAYOUT_H_COMPACT, TEST_FPS_LAYOUT_H_HD, TEST_FPS_LAYOUT_H_FHD, TEST_FPS_LAYOUT_H_QHD
    };
    static const float scales[TEST_FPS_LAYOUT_SCALE_COUNT] = {
        TEST_FPS_LAYOUT_SCALE_100, TEST_FPS_LAYOUT_SCALE_125, TEST_FPS_LAYOUT_SCALE_150
    };
    for (uint32_t r = 0U; r < TEST_FPS_LAYOUT_RES_COUNT; ++r) {
        for (uint32_t s = 0U; s < TEST_FPS_LAYOUT_SCALE_COUNT; ++s) {
            FpsUiTheme theme = {0};
            TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));
            theme.text_scale = scales[s];
            FpsHudLayout layout = {0};
            TEST_CHECK_OK(ctx, fps_hud_layout_compute(&theme, widths[r], heights[r], &layout));
            TEST_CHECK_OK(ctx, fps_hud_layout_validate_no_overlap(&layout, widths[r], heights[r]));
            TEST_CHECK_TRUE(ctx, layout.weapon_name_rect.width > 0.0f);
            TEST_CHECK_TRUE(ctx, layout.tooltip_keycap_rect.height > 0.0f);
            TEST_CHECK_TRUE(ctx, layout.tooltip_action_rect.width > 0.0f);
            FpsHudLayout bad = layout;
            bad.ammo_reserve_rect = bad.ammo_mag_rect;
            TEST_CHECK_RESULT(ctx, fps_hud_layout_validate_no_overlap(&bad, widths[r], heights[r]),
                ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
        }
    }
}

void test_fps_hud_layout_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_HUD_LAYOUT_CASE_COMPACT, test_layout_compact },
        { TEST_FPS_HUD_LAYOUT_CASE_HD, test_layout_hd },
        { TEST_FPS_HUD_LAYOUT_CASE_FHD, test_layout_fhd },
        { TEST_FPS_HUD_LAYOUT_CASE_QHD, test_layout_qhd },
        { TEST_FPS_HUD_LAYOUT_CASE_ODD, test_layout_odd_stride },
        { TEST_FPS_HUD_LAYOUT_CASE_OVERLAP, test_layout_overlap_checks },
        { TEST_FPS_HUD_LAYOUT_CASE_NULL, test_layout_null_guards },
        { TEST_FPS_HUD_LAYOUT_CASE_MATRIX, test_layout_scale_matrix }
    };
    TestSuiteDesc suite = {
        TEST_FPS_HUD_LAYOUT_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
