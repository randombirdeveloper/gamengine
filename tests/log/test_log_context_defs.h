#ifndef TESTS_LOG_TEST_LOG_CONTEXT_DEFS_H
#define TESTS_LOG_TEST_LOG_CONTEXT_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_LOG_CTX_SUITE_NAME "log_context"
#define TEST_CASE_LOG_CTX_SEVERITY_FILTER_AND_FIELDS "severity_parse_filter_and_structured_emit"
#define TEST_CASE_LOG_CTX_INVALID_INPUTS_AND_OOM "invalid_inputs_sink_cap_and_oom"

#define TEST_LOG_CODE_BOOT "diag.engine.boot_ok"
#define TEST_LOG_CODE_TRACE "diag.engine.trace_tick"
#define TEST_LOG_FIELD_ENTITIES "entities"
#define TEST_LOG_FIELD_FPS "fps"
#define TEST_LOG_FIELD_VSYNC "vsync"
#define TEST_LOG_FIELD_LOCALE "locale"
#define TEST_LOG_VAL_ENTITIES ((int64_t)512LL)
#define TEST_LOG_VAL_FPS 60.0
#define TEST_LOG_VAL_LOCALE "tr-TR"
#define TEST_LOG_BAD_SEV "verbose_unknown"
#define TEST_LOG_MEM_CAP ((size_t)8U)

#endif
