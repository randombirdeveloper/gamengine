#ifndef TESTS_EDITOR_TEST_EDITOR_PROFILER_HUD_DEFS_H
#define TESTS_EDITOR_TEST_EDITOR_PROFILER_HUD_DEFS_H

#include <stdint.h>

#define TEST_PROFILER_HUD_SUITE_NAME "editor.profiler_hud"
#define TEST_CASE_PROFILER_INIT "editor_profiler_hud_init_and_state"
#define TEST_CASE_PROFILER_UPDATE "editor_profiler_hud_update_and_render"
#define TEST_CASE_PROFILER_INVALID "editor_profiler_hud_invalid_arguments"

#define TEST_PROFILER_FB_W 640U
#define TEST_PROFILER_FB_H 480U
#define TEST_PROFILER_FB_PIXELS (640U * 480U)

#define TEST_PROFILER_DELTA 0.01666667f
#define TEST_PROFILER_DRAWCALLS 15U
#define TEST_PROFILER_ACTIVE_BYTES 1048576U
#define TEST_PROFILER_PEAK_BYTES 2097152U

#endif
