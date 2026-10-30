#ifndef TEST_ENGINE_HOST_DEFS_H
#define TEST_ENGINE_HOST_DEFS_H

#include <stdint.h>

#define TEST_ENGINE_HOST_SUITE_NAME "host.engine_host"
#define TEST_HOST_TICK_DELTA 0.0166667f
#define TEST_HOST_TICK_COUNT_EXPECTED 3ULL
#define TEST_HOST_OOM_COUNT 1u
#define TEST_HOST_U32_ONE 1u
#define TEST_HOST_U32_ZERO 0u

#define TEST_CASE_HOST_LIFECYCLE "host_lifecycle_and_tick"
#define TEST_CASE_HOST_INVALID_ARGS "host_invalid_args"
#define TEST_CASE_HOST_OOM "host_oom"

#endif
