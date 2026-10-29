#ifndef TESTS_CORE_TEST_ENGINE_APP_PACER_DEFS_H
#define TESTS_CORE_TEST_ENGINE_APP_PACER_DEFS_H

#include <stddef.h>

#define TEST_PACER_SUITE_NAME "core.engine_app_pacer"
#define TEST_CASE_PACER_LIFECYCLE "pacer_lifecycle_and_tick"
#define TEST_CASE_PACER_HEADLESS "pacer_headless_limit"
#define TEST_CASE_PACER_INVALID "pacer_invalid_args"

#define TEST_PACER_HEADLESS_LIMIT ((size_t)3U)
#define TEST_PACER_LARGE_LIMIT ((size_t)1000U)

#endif
