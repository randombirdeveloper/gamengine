#ifndef TESTS_CORE_TEST_ENGINE_APP_DEFS_H
#define TESTS_CORE_TEST_ENGINE_APP_DEFS_H

#include <stdint.h>

#define TEST_ENGINE_APP_SUITE_NAME "core.engine_app"
#define TEST_CASE_ENGINE_APP_LIFECYCLE "engine_app_lifecycle_and_headless_run"
#define TEST_CASE_ENGINE_APP_INVALID_ARGS "engine_app_invalid_arguments_and_oom"

#define TEST_ENGINE_APP_CLI_ARG_COUNT 2
#define TEST_ENGINE_APP_PROG_NAME "test_engine_app"
#define TEST_ENGINE_APP_FLAG_HEADLESS "--headless"

#define TEST_ENGINE_APP_OOM_MAX_CALLS ((uint64_t)160ULL)

#endif
