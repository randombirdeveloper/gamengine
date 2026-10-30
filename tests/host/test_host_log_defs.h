#ifndef TEST_HOST_LOG_DEFS_H
#define TEST_HOST_LOG_DEFS_H

#include <stdint.h>

#define TEST_HOST_LOG_SUITE_NAME "host.log"
#define TEST_HOST_LOG_MSG "test diagnostic event"
#define TEST_HOST_LOG_USER_DATA_MAGIC 0x12345678u
#define TEST_HOST_LOG_ZERO_SZ 0u
#define TEST_HOST_LOG_ONE_U32 1u
#define TEST_HOST_LOG_ZERO_U32 0u
#define TEST_HOST_LOG_OOM_COUNT 1u

#define TEST_CASE_HOST_LOG_CREATE_AND_EMIT "host_log_create_and_emit"
#define TEST_CASE_HOST_LOG_INVALID_ARGS "host_log_invalid_args"
#define TEST_CASE_HOST_LOG_OOM "host_log_oom"

#endif
