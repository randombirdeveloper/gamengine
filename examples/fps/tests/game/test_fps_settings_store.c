#include "game/test_fps_settings_store.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "game/fps_settings_store.h"
#include "game/test_fps_settings_store_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "vfs/vfs_context.h"

static void test_settings_store_invalid_args(TestCaseContext *ctx)
{
    FpsSettings s = {0};
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_store_load(NULL, NULL, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_store_save(NULL, NULL)));
    TEST_CHECK_TRUE(ctx, engine_result_is_error(fps_settings_store_save(&s, NULL)));
}

static void test_settings_store_roundtrip(TestCaseContext *ctx)
{
    Allocator *allocator = ctx->allocator;
    VfsContext vfs = {0};
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_create(allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FPS_SETTINGS_STORE_SCHEME_USER), I32_ZERO, vfs_backend_mock_as_backend(mock), true));

    FpsSettings s = {0};
    TEST_CHECK_OK(ctx, fps_settings_default(&s));
    s.graphics.width = TEST_FPS_SETTINGS_STORE_TEST_WIDTH;
    s.graphics.height = TEST_FPS_SETTINGS_STORE_TEST_HEIGHT;
    s.general.text_scale = TEST_FPS_SETTINGS_STORE_TEST_SCALE;

    TEST_CHECK_OK(ctx, fps_settings_store_save(&s, &vfs));

    FpsSettings loaded = {0};
    TEST_CHECK_OK(ctx, fps_settings_store_load(&loaded, &vfs, allocator));
    TEST_CHECK_U32_EQ(ctx, loaded.graphics.width, TEST_FPS_SETTINGS_STORE_TEST_WIDTH);
    TEST_CHECK_U32_EQ(ctx, loaded.graphics.height, TEST_FPS_SETTINGS_STORE_TEST_HEIGHT);
    TEST_CHECK_FLOAT_NEAR(ctx, loaded.general.text_scale, TEST_FPS_SETTINGS_STORE_TEST_SCALE, TEST_FPS_SETTINGS_STORE_EPSILON);

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
}

void test_fps_settings_store_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SETTINGS_STORE_CASE_INVALID, test_settings_store_invalid_args },
        { TEST_FPS_SETTINGS_STORE_CASE_ROUNDTRIP, test_settings_store_roundtrip }
    };
    TestSuiteDesc suite = {
        .suite_name = TEST_FPS_SETTINGS_STORE_SUITE,
        .cases = cases,
        .case_count = sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
