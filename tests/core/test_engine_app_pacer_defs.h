#ifndef TESTS_CORE_TEST_ENGINE_APP_PACER_DEFS_H
#define TESTS_CORE_TEST_ENGINE_APP_PACER_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_PACER_SUITE_NAME "core.engine_app_pacer"
#define TEST_CASE_PACER_LIFECYCLE "pacer_lifecycle_and_tick"
#define TEST_CASE_PACER_HEADLESS "pacer_headless_limit"
#define TEST_CASE_PACER_INVALID "pacer_invalid_args"
#define TEST_CASE_PACER_VSYNC "pacer_vsync_no_sleep"
#define TEST_CASE_PACER_DRIFT "pacer_frame_limiter_drift"
#define TEST_CASE_PACER_RESET "pacer_reset_reference"

#define TEST_PACER_HEADLESS_LIMIT ((size_t)3U)
#define TEST_PACER_LARGE_LIMIT ((size_t)1000U)
#define TEST_PACER_TARGET_FPS ((uint32_t)60U)
#define TEST_PACER_MOCK_FREQ ((uint64_t)60000000ULL)
#define TEST_PACER_FRAME_TICKS ((uint64_t)1000000ULL)

#endif
