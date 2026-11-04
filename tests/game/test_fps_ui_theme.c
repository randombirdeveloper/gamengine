#include "game/test_fps_ui_theme.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_ui_theme.h"
#include "game/test_fps_ui_theme_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "vfs/vfs_backend_mock.h"

static void test_theme_defaults(TestCaseContext *ctx)
{
    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));
    TEST_CHECK_FLOAT_NEAR(ctx, theme.font_size_primary, FPS_UI_DEFAULT_FS_PRIMARY, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.font_size_title, FPS_UI_DEFAULT_FS_TITLE, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.font_size_body, FPS_UI_DEFAULT_FS_BODY, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.font_size_caption, FPS_UI_DEFAULT_FS_CAPTION, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.line_height_factor, FPS_UI_DEFAULT_LH_FACTOR, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.text_scale, FPS_UI_DEFAULT_TEXT_SCALE, TEST_FPS_UI_THEME_EPSILON);
}

static void test_theme_load_valid(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));

    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("config"), I32_ZERO, vfs_backend_mock_as_backend(mock), true));

    const char *cfg_data = TEST_FPS_UI_CONFIG_VALID;
    ByteSpan span = { (const uint8_t *)cfg_data, strlen(cfg_data) };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr("fps_ui.cfg"), span, U64_ZERO));

    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_load(&vfs, ctx->allocator, &theme));
    TEST_CHECK_FLOAT_NEAR(ctx, theme.font_size_primary, 30.0f, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.text_scale, 1.2f, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.margin_compact, 14.0f, TEST_FPS_UI_THEME_EPSILON);

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_theme_corrupt_bounds(TestCaseContext *ctx)
{
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));

    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr("config"), I32_ZERO, vfs_backend_mock_as_backend(mock), true));

    const char *cfg_data = TEST_FPS_UI_CONFIG_CORRUPT;
    ByteSpan span = { (const uint8_t *)cfg_data, strlen(cfg_data) };
    TEST_CHECK_OK(ctx, vfs_backend_mock_put_file(mock, string_view_from_cstr("fps_ui.cfg"), span, U64_ZERO));

    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_load(&vfs, ctx->allocator, &theme));
    TEST_CHECK_FLOAT_NEAR(ctx, theme.font_size_primary, FPS_UI_DEFAULT_FS_PRIMARY, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.line_height_factor, FPS_UI_DEFAULT_LH_FACTOR, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, theme.margin_compact, FPS_UI_DEFAULT_MARGIN_COMPACT, TEST_FPS_UI_THEME_EPSILON);

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

static void test_theme_profiles(TestCaseContext *ctx)
{
    FpsUiTheme theme = {0};
    TEST_CHECK_OK(ctx, fps_ui_theme_default(&theme));

    TEST_CHECK_U32_EQ(ctx, fps_ui_theme_resolve_profile(&theme, 360.0f), FPS_UI_PROFILE_COMPACT);
    TEST_CHECK_U32_EQ(ctx, fps_ui_theme_resolve_profile(&theme, 480.0f), FPS_UI_PROFILE_COMPACT);
    TEST_CHECK_U32_EQ(ctx, fps_ui_theme_resolve_profile(&theme, 720.0f), FPS_UI_PROFILE_HD);
    TEST_CHECK_U32_EQ(ctx, fps_ui_theme_resolve_profile(&theme, 1080.0f), FPS_UI_PROFILE_FHD);
    TEST_CHECK_U32_EQ(ctx, fps_ui_theme_resolve_profile(&theme, 1440.0f), FPS_UI_PROFILE_QHD);

    TEST_CHECK_FLOAT_NEAR(ctx, fps_ui_theme_get_margin(&theme, FPS_UI_PROFILE_COMPACT), FPS_UI_DEFAULT_MARGIN_COMPACT, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, fps_ui_theme_get_margin(&theme, FPS_UI_PROFILE_FHD), FPS_UI_DEFAULT_MARGIN_FHD, TEST_FPS_UI_THEME_EPSILON);

    TEST_CHECK_FLOAT_NEAR(ctx, fps_ui_theme_get_scale(&theme, FPS_UI_PROFILE_COMPACT), FPS_UI_PROFILE_SCALE_COMPACT, TEST_FPS_UI_THEME_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, fps_ui_theme_get_scale(&theme, FPS_UI_PROFILE_FHD), FPS_UI_PROFILE_SCALE_FHD, TEST_FPS_UI_THEME_EPSILON);
}

static void test_theme_null_guards(TestCaseContext *ctx)
{
    FpsUiTheme theme = {0};
    TEST_CHECK_RESULT(ctx, fps_ui_theme_default(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_theme_load(NULL, NULL, &theme), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_theme_load(NULL, ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static EngineResult oom_theme_op(Allocator *allocator, void *user_data)
{
    (void)user_data;
    VfsContext vfs = {0};
    EngineResult status = vfs_context_create(allocator, &vfs);
    if (status != ENGINE_RESULT_OK) return status;

    VfsBackendMock *mock = NULL;
    status = vfs_backend_mock_create(allocator, false, &mock);
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_mount(&vfs, string_view_from_cstr("config"), I32_ZERO, vfs_backend_mock_as_backend(mock), true);
    }
    if (status == ENGINE_RESULT_OK) {
        const char *cfg_data = TEST_FPS_UI_CONFIG_VALID;
        ByteSpan span = { (const uint8_t *)cfg_data, strlen(cfg_data) };
        status = vfs_backend_mock_put_file(mock, string_view_from_cstr("fps_ui.cfg"), span, U64_ZERO);
    }
    if (status == ENGINE_RESULT_OK) {
        FpsUiTheme theme = {0};
        status = fps_ui_theme_load(&vfs, allocator, &theme);
    }

    engine_result_ignore(vfs_context_destroy(&vfs));
    return status;
}

static void test_theme_oom(TestCaseContext *ctx)
{
    fixture_memory_run_oom_sweep(ctx, oom_theme_op, NULL, TEST_FPS_UI_THEME_OOM_LIMIT);
}

void test_fps_ui_theme_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_UI_THEME_CASE_DEFAULT, test_theme_defaults },
        { TEST_FPS_UI_THEME_CASE_LOAD, test_theme_load_valid },
        { TEST_FPS_UI_THEME_CASE_CORRUPT, test_theme_corrupt_bounds },
        { TEST_FPS_UI_THEME_CASE_PROFILES, test_theme_profiles },
        { TEST_FPS_UI_THEME_CASE_NULL, test_theme_null_guards },
        { TEST_FPS_UI_THEME_CASE_OOM, test_theme_oom }
    };
    TestSuiteDesc suite = {
        TEST_FPS_UI_THEME_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
