#include "game/test_dungeon_menu.h"
#include <string.h>
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/dungeon_menu.h"
#include "game/test_dungeon_menu_defs.h"
#include "platform/platform_defs.h"

static EngineResult menu_oom_op(Allocator *allocator, void *user_data)
{
    (void)user_data;
    DungeonMenu *m = NULL;
    EngineResult res = dungeon_menu_create(allocator, &m);
    if (res == ENGINE_RESULT_OK) {
        res = dungeon_menu_destroy(m);
    }
    return res;
}

static void test_menu_lifecycle(TestCaseContext *ctx)
{
    DungeonMenu *menu = NULL;

    TEST_CHECK_OK(ctx, dungeon_menu_create(ctx->allocator, &menu));
    TEST_CHECK_NOT_NULL(ctx, menu);
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_open(menu));

    dungeon_menu_toggle(menu);
    TEST_CHECK_TRUE(ctx, dungeon_menu_is_open(menu));

    dungeon_menu_toggle(menu);
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_open(menu));

    dungeon_menu_open(menu);
    TEST_CHECK_TRUE(ctx, dungeon_menu_is_open(menu));

    dungeon_menu_close(menu);
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_open(menu));

    TEST_CHECK_OK(ctx, dungeon_menu_destroy(menu));
}

static void test_menu_navigation(TestCaseContext *ctx)
{
    DungeonMenu *menu = NULL;

    TEST_CHECK_OK(ctx, dungeon_menu_create(ctx->allocator, &menu));
    dungeon_menu_open(menu);

    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_DOWN);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_DOWN);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_RETURN);

    TEST_CHECK_FALSE(ctx, dungeon_menu_is_scanlines_enabled(menu));
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_SPACE);
    TEST_CHECK_TRUE(ctx, dungeon_menu_is_scanlines_enabled(menu));
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_SPACE);
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_scanlines_enabled(menu));

    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_DOWN);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_SPACE);
    TEST_CHECK_TRUE(ctx, dungeon_menu_is_glow_boost_enabled(menu));

    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_DOWN);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_SPACE);
    TEST_CHECK_TRUE(ctx, dungeon_menu_is_brightness_high(menu));

    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_ESCAPE);

    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_W);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_W);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_RETURN);
    TEST_CHECK_TRUE(ctx, dungeon_menu_is_restart_requested(menu));
    dungeon_menu_clear_restart_requested(menu);
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_restart_requested(menu));

    dungeon_menu_open(menu);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_UP);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_RETURN);
    TEST_CHECK_TRUE(ctx, dungeon_menu_is_quit_requested(menu));
    dungeon_menu_clear_quit_requested(menu);
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_quit_requested(menu));

    TEST_CHECK_OK(ctx, dungeon_menu_destroy(menu));
}

static void test_menu_render_crt(TestCaseContext *ctx)
{
    DungeonMenu *menu = NULL;
    uint32_t buffer[TEST_MENU_FB_W * TEST_MENU_FB_H];
    memset(buffer, (int)U32_ZERO, sizeof(buffer));

    TEST_CHECK_OK(ctx, dungeon_menu_create(ctx->allocator, &menu));
    dungeon_menu_open(menu);

    dungeon_menu_render(menu, buffer, TEST_MENU_FB_W, TEST_MENU_FB_H);
    bool has_pixels = false;
    size_t total = (size_t)TEST_MENU_FB_W * (size_t)TEST_MENU_FB_H;
    for (size_t i = SIZE_ZERO; i < total; i += SIZE_ONE) {
        if (buffer[i] != U32_ZERO) {
            has_pixels = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_pixels);

    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_DOWN);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_RETURN);
    dungeon_menu_render(menu, buffer, TEST_MENU_FB_W, TEST_MENU_FB_H);

    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_ESCAPE);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_DOWN);
    dungeon_menu_handle_key_down(menu, (uint32_t)PLATFORM_SCANCODE_RETURN);
    dungeon_menu_render(menu, buffer, TEST_MENU_FB_W, TEST_MENU_FB_H);

    dungeon_menu_apply_crt(menu, buffer, TEST_MENU_FB_W, TEST_MENU_FB_H);

    TEST_CHECK_OK(ctx, dungeon_menu_destroy(menu));
}

static void test_menu_bounds(TestCaseContext *ctx)
{
    uint32_t buffer[TEST_MENU_FB_W * TEST_MENU_FB_H];

    TEST_CHECK_RESULT(ctx, dungeon_menu_create(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_menu_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    dungeon_menu_toggle(NULL);
    dungeon_menu_open(NULL);
    dungeon_menu_close(NULL);
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_open(NULL));
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_quit_requested(NULL));
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_restart_requested(NULL));
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_scanlines_enabled(NULL));
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_glow_boost_enabled(NULL));
    TEST_CHECK_FALSE(ctx, dungeon_menu_is_brightness_high(NULL));
    dungeon_menu_clear_quit_requested(NULL);
    dungeon_menu_clear_restart_requested(NULL);

    dungeon_menu_handle_key_down(NULL, (uint32_t)PLATFORM_SCANCODE_ESCAPE);
    dungeon_menu_render(NULL, buffer, TEST_MENU_FB_W, TEST_MENU_FB_H);
    dungeon_menu_apply_crt(NULL, buffer, TEST_MENU_FB_W, TEST_MENU_FB_H);
}

static void test_menu_oom(TestCaseContext *ctx)
{
    fixture_memory_run_oom_sweep(ctx, menu_oom_op, NULL, TEST_MENU_OOM_MAX_CALLS);
}

static const TestCaseDesc MENU_TEST_CASES[] = {
    { TEST_MENU_CASE_LIFECYCLE, test_menu_lifecycle },
    { TEST_MENU_CASE_NAV, test_menu_navigation },
    { TEST_MENU_CASE_RENDER, test_menu_render_crt },
    { TEST_MENU_CASE_BOUNDS, test_menu_bounds },
    { TEST_MENU_CASE_OOM, test_menu_oom }
};

void test_dungeon_menu_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_MENU_SUITE_NAME;
    suite.cases = MENU_TEST_CASES;
    suite.case_count = sizeof(MENU_TEST_CASES) / sizeof(MENU_TEST_CASES[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
