#ifndef LOG_LOG_DEFS_H
#define LOG_LOG_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define LOG_SEVERITY_NAME_TRACE "trace"
#define LOG_SEVERITY_NAME_DEBUG "debug"
#define LOG_SEVERITY_NAME_INFO "info"
#define LOG_SEVERITY_NAME_WARN "warn"
#define LOG_SEVERITY_NAME_ERROR "error"
#define LOG_SEVERITY_NAME_FATAL "fatal"

#define LOG_MAX_SINKS ((size_t)8U)
#define LOG_MAX_RECORD_FIELDS ((size_t)8U)
#define LOG_MAX_CODE_BYTES ((size_t)96U)
#define LOG_MAX_FIELD_NAME_BYTES ((size_t)48U)
#define LOG_MAX_FIELD_STRING_BYTES ((size_t)128U)

#define LOG_INTERN_INITIAL_CAPACITY ((size_t)64U)
#define LOG_INTERN_PAGE_BYTES ((size_t)2048U)

#define LOG_VFS_INITIAL_BUFFER_BYTES ((size_t)1024U)
#define LOG_VFS_GROWTH_MULTIPLIER ((size_t)2U)
#define LOG_VFS_MAX_URI_BYTES ((size_t)256U)
#define LOG_INT64_FMT_BUF_BYTES ((size_t)32U)

#define LOG_BOOL_TRUE_TOKEN "true"
#define LOG_BOOL_FALSE_TOKEN "false"
#define LOG_NAN_TOKEN "nan"
#define LOG_KEY_SEQ "seq="
#define LOG_KEY_LEVEL " level="
#define LOG_KEY_CODE " code="

#define LOG_CHAR_SPACE ' '
#define LOG_CHAR_EQUALS '='
#define LOG_CHAR_QUOTE '"'
#define LOG_CHAR_NEWLINE '\n'
#define LOG_CHAR_DOT '.'
#define LOG_CHAR_MINUS '-'
#define LOG_CHAR_ZERO '0'

#define LOG_FLOAT_FRAC_SCALE_I64 ((int64_t)1000LL)
#define LOG_FLOAT_FRAC_DIGITS ((size_t)3U)
#define LOG_FLOAT_DECIMAL_BASE ((int64_t)10LL)
#define LOG_INT64_ZERO ((int64_t)0LL)
#define LOG_FLOAT_ROUND_BIAS 0.5
#define LOG_FLOAT_ZERO 0.0
#define LOG_FLOAT_MAX_SAFE 9.0e15

#endif
