#include "platform/test_platform_events.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"
#include "platform/test_platform_events_defs.h"

static void test_platform_events_classification(TestCaseContext *ctx)
{
    TEST_CHECK_TRUE(ctx, platform_event_is_window(PLATFORM_EVENT_WINDOW_CLOSE));
    TEST_CHECK_TRUE(ctx, platform_event_is_window(PLATFORM_EVENT_WINDOW_RESIZED));
    TEST_CHECK_FALSE(ctx, platform_event_is_window(PLATFORM_EVENT_KEY_DOWN));

    TEST_CHECK_TRUE(ctx, platform_event_is_key(PLATFORM_EVENT_KEY_DOWN));
    TEST_CHECK_TRUE(ctx, platform_event_is_key(PLATFORM_EVENT_KEY_UP));
    TEST_CHECK_TRUE(ctx, platform_event_is_key(PLATFORM_EVENT_TEXT_INPUT));
    TEST_CHECK_FALSE(ctx, platform_event_is_key(PLATFORM_EVENT_MOUSE_MOTION));

    TEST_CHECK_TRUE(ctx, platform_event_is_mouse(PLATFORM_EVENT_MOUSE_MOTION));
    TEST_CHECK_TRUE(ctx, platform_event_is_mouse(PLATFORM_EVENT_MOUSE_BUTTON_DOWN));
    TEST_CHECK_TRUE(ctx, platform_event_is_mouse(PLATFORM_EVENT_MOUSE_WHEEL));
    TEST_CHECK_FALSE(ctx, platform_event_is_mouse(PLATFORM_EVENT_GAMEPAD_ADDED));

    TEST_CHECK_TRUE(ctx, platform_event_is_gamepad(PLATFORM_EVENT_GAMEPAD_ADDED));
    TEST_CHECK_TRUE(ctx, platform_event_is_gamepad(PLATFORM_EVENT_GAMEPAD_BUTTON_DOWN));
    TEST_CHECK_TRUE(ctx, platform_event_is_gamepad(PLATFORM_EVENT_GAMEPAD_AXIS_MOTION));
    TEST_CHECK_FALSE(ctx, platform_event_is_gamepad(PLATFORM_EVENT_NONE));
}

static void test_platform_events_scancode_names(TestCaseContext *ctx)
{
    StringView str_a = string_view_from_cstr(TEST_EVENTS_STR_A);
    StringView str_space = string_view_from_cstr(TEST_EVENTS_STR_SPACE);
    StringView str_inv = string_view_from_cstr(TEST_EVENTS_STR_INVALID);
    StringView str_empty = {0};

    TEST_CHECK_TRUE(ctx, platform_scancode_from_name(str_a) == PLATFORM_SCANCODE_A);
    TEST_CHECK_TRUE(ctx, platform_scancode_from_name(str_space) == PLATFORM_SCANCODE_SPACE);
    TEST_CHECK_TRUE(ctx, platform_scancode_from_name(str_inv) == PLATFORM_SCANCODE_UNKNOWN);
    TEST_CHECK_TRUE(ctx, platform_scancode_from_name(str_empty) == PLATFORM_SCANCODE_UNKNOWN);

    TEST_CHECK_STR_VIEW_EQ(
        ctx,
        string_view_from_cstr(platform_scancode_name(PLATFORM_SCANCODE_A)),
        str_a);
    TEST_CHECK_STR_VIEW_EQ(
        ctx,
        string_view_from_cstr(platform_scancode_name(PLATFORM_SCANCODE_SPACE)),
        str_space);
    TEST_CHECK_TRUE(
        ctx,
        platform_scancode_name((PlatformScancode)PLATFORM_SCANCODE_COUNT) != NULL);
}

static const TestCaseDesc k_platform_events_cases[] = {
    {TEST_CASE_EVENTS_CLASSIFY, test_platform_events_classification},
    {TEST_CASE_EVENTS_NAMES, test_platform_events_scancode_names}};

void test_platform_events_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_EVENTS_SUITE_NAME;
    suite.cases = k_platform_events_cases;
    suite.case_count = sizeof(k_platform_events_cases) / sizeof(k_platform_events_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
