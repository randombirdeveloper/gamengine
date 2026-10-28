#include "platform/backend_sdl3/test_sdl3_event_translator.h"
#include <SDL3/SDL_events.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "platform/backend_sdl3/sdl3_event_translator.h"
#include "platform/backend_sdl3/test_sdl3_event_translator_defs.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"

static void test_keyboard_scancodes_and_utf8(TestCaseContext *ctx)
{
    SDL_Event sdl_ev = {0};
    PlatformEvent plat_ev = {0};

    TEST_CHECK_TRUE(
        ctx,
        sdl3_event_translate_scancode(SDL_SCANCODE_SPACE) == PLATFORM_SCANCODE_SPACE);
    TEST_CHECK_TRUE(
        ctx,
        sdl3_event_translate_scancode(SDL_SCANCODE_W) == PLATFORM_SCANCODE_W);
    TEST_CHECK_TRUE(
        ctx,
        sdl3_event_translate_scancode(SDL_SCANCODE_ESCAPE) == PLATFORM_SCANCODE_ESCAPE);

    sdl_ev.type = SDL_EVENT_KEY_DOWN;
    sdl_ev.common.timestamp = TEST_SDL3_SAMPLE_TIMESTAMP;
    sdl_ev.key.scancode = SDL_SCANCODE_A;
    sdl_ev.key.mod = SDL_KMOD_LSHIFT;
    sdl_ev.key.repeat = false;

    TEST_CHECK_TRUE(ctx, sdl3_event_translate(&sdl_ev, &plat_ev));
    TEST_CHECK_TRUE(ctx, plat_ev.type == PLATFORM_EVENT_KEY_DOWN);
    TEST_CHECK_U64_EQ(ctx, plat_ev.timestamp_ticks, TEST_SDL3_SAMPLE_TIMESTAMP);
    TEST_CHECK_TRUE(ctx, plat_ev.data.key.scancode == PLATFORM_SCANCODE_A);
    TEST_CHECK_TRUE(ctx, (plat_ev.data.key.modifiers & PLATFORM_MOD_LSHIFT) != U16_ZERO);
    TEST_CHECK_FALSE(ctx, plat_ev.data.key.is_repeat);

    memset(&sdl_ev, (int)BYTE_ZERO, sizeof(sdl_ev));
    sdl_ev.type = SDL_EVENT_TEXT_INPUT;
    sdl_ev.common.timestamp = TEST_SDL3_SAMPLE_TIMESTAMP;
    sdl_ev.text.text = TEST_SDL3_SAMPLE_TEXT;

    TEST_CHECK_TRUE(ctx, sdl3_event_translate(&sdl_ev, &plat_ev));
    TEST_CHECK_TRUE(ctx, plat_ev.type == PLATFORM_EVENT_TEXT_INPUT);
    TEST_CHECK_STR_VIEW_EQ(
        ctx,
        string_view_from_parts(plat_ev.data.text.text_utf8, plat_ev.data.text.length_bytes),
        string_view_from_parts(TEST_SDL3_SAMPLE_TEXT, TEST_SDL3_SAMPLE_TEXT_LEN));
}

static void test_mouse_buttons_and_window_events(TestCaseContext *ctx)
{
    SDL_Event sdl_ev = {0};
    PlatformEvent plat_ev = {0};

    sdl_ev.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    sdl_ev.common.timestamp = TEST_SDL3_SAMPLE_TIMESTAMP;
    sdl_ev.button.button = SDL_BUTTON_LEFT;
    sdl_ev.button.x = TEST_SDL3_MOUSE_X;
    sdl_ev.button.y = TEST_SDL3_MOUSE_Y;
    sdl_ev.button.clicks = BYTE_ONE;

    TEST_CHECK_TRUE(ctx, sdl3_event_translate(&sdl_ev, &plat_ev));
    TEST_CHECK_TRUE(ctx, plat_ev.type == PLATFORM_EVENT_MOUSE_BUTTON_DOWN);
    TEST_CHECK_TRUE(ctx, plat_ev.data.mouse_button.button == PLATFORM_MOUSE_BUTTON_LEFT);
    TEST_CHECK_TRUE(ctx, plat_ev.data.mouse_button.x == TEST_SDL3_MOUSE_X);
    TEST_CHECK_TRUE(ctx, plat_ev.data.mouse_button.y == TEST_SDL3_MOUSE_Y);

    memset(&sdl_ev, (int)BYTE_ZERO, sizeof(sdl_ev));
    sdl_ev.type = SDL_EVENT_WINDOW_RESIZED;
    sdl_ev.common.timestamp = TEST_SDL3_SAMPLE_TIMESTAMP;
    sdl_ev.window.data1 = TEST_SDL3_SAMPLE_WIDTH;
    sdl_ev.window.data2 = TEST_SDL3_SAMPLE_HEIGHT;

    TEST_CHECK_TRUE(ctx, sdl3_event_translate(&sdl_ev, &plat_ev));
    TEST_CHECK_TRUE(ctx, plat_ev.type == PLATFORM_EVENT_WINDOW_RESIZED);
    TEST_CHECK_U32_EQ(ctx, plat_ev.data.window.width, (uint32_t)TEST_SDL3_SAMPLE_WIDTH);
    TEST_CHECK_U32_EQ(ctx, plat_ev.data.window.height, (uint32_t)TEST_SDL3_SAMPLE_HEIGHT);

    TEST_CHECK_FALSE(ctx, sdl3_event_translate(NULL, &plat_ev));
    TEST_CHECK_FALSE(ctx, sdl3_event_translate(&sdl_ev, NULL));
}

static const TestCaseDesc k_sdl3_trans_cases[] = {
    {TEST_CASE_SDL3_TRANS_KEYS_AND_TEXT, test_keyboard_scancodes_and_utf8},
    {TEST_CASE_SDL3_TRANS_MOUSE_AND_WINDOW, test_mouse_buttons_and_window_events}};

void test_sdl3_event_translator_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_SDL3_TRANS_SUITE_NAME;
    suite.cases = k_sdl3_trans_cases;
    suite.case_count = sizeof(k_sdl3_trans_cases) / sizeof(k_sdl3_trans_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
