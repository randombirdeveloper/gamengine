#ifndef PLATFORM_BACKEND_SDL3_TEST_SDL3_EVENT_TRANSLATOR_DEFS_H
#define PLATFORM_BACKEND_SDL3_TEST_SDL3_EVENT_TRANSLATOR_DEFS_H

#include <stdint.h>

#define TEST_SDL3_TRANS_SUITE_NAME "platform.sdl3_event_translator"
#define TEST_CASE_SDL3_TRANS_KEYS_AND_TEXT "sdl3_translate_keyboard_scancodes_and_utf8"
#define TEST_CASE_SDL3_TRANS_MOUSE_AND_WINDOW "sdl3_translate_mouse_buttons_and_window_events"

#define TEST_SDL3_SAMPLE_TEXT "Hello UTF-8 \xC3\x9C\xC5\x9F"
#define TEST_SDL3_SAMPLE_TEXT_LEN ((size_t)16U)
#define TEST_SDL3_SAMPLE_TIMESTAMP ((uint64_t)12345ULL)
#define TEST_SDL3_SAMPLE_WIDTH ((int32_t)1920)
#define TEST_SDL3_SAMPLE_HEIGHT ((int32_t)1080)
#define TEST_SDL3_MOUSE_X (150.0f)
#define TEST_SDL3_MOUSE_Y (300.0f)

#endif
