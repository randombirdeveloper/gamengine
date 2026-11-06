#ifndef TESTS_PLATFORM_TEST_PLATFORM_WINDOW_DEFS_H
#define TESTS_PLATFORM_TEST_PLATFORM_WINDOW_DEFS_H

#include <stdint.h>

#define TEST_PLATFORM_WINDOW_SUITE_NAME "platform.platform_window"
#define TEST_CASE_PLATFORM_WINDOW_LIFECYCLE "platform_window_create_events_and_destroy"
#define TEST_CASE_PLATFORM_WINDOW_EVENTS "platform_events_scancode_lookup_and_categories"
#define TEST_CASE_PLATFORM_WINDOW_DISPLAY "platform_window_display_settings"

#define TEST_PLATFORM_CUSTOM_WIDTH ((uint32_t)800U)
#define TEST_PLATFORM_CUSTOM_HEIGHT ((uint32_t)600U)
#define TEST_PLATFORM_TEST_DPI_SCALE (1.5f)
#define TEST_PLATFORM_TITLE_TEXT "Engine Test Window"
#define TEST_PLATFORM_SCANCODE_SPACE_STR "space"
#define TEST_PLATFORM_SCANCODE_W_STR "w"
#define TEST_PLATFORM_SCANCODE_ESCAPE_STR "escape"

#endif
