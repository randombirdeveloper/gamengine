#ifndef LOG_LOG_CONTEXT_H
#define LOG_LOG_CONTEXT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "containers/string_intern.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"

typedef enum LogSeverity {
    LOG_SEVERITY_TRACE = 0,
    LOG_SEVERITY_DEBUG = 1,
    LOG_SEVERITY_INFO = 2,
    LOG_SEVERITY_WARN = 3,
    LOG_SEVERITY_ERROR = 4,
    LOG_SEVERITY_FATAL = 5
} LogSeverity;

typedef enum LogFieldType {
    LOG_FIELD_TYPE_INT64 = 1,
    LOG_FIELD_TYPE_FLOAT64 = 2,
    LOG_FIELD_TYPE_BOOL = 3,
    LOG_FIELD_TYPE_STRING = 4
} LogFieldType;

typedef struct LogField {
    StringView key;
    LogFieldType type;
    int64_t int64_value;
    double float64_value;
    bool bool_value;
    StringView string_value;
} LogField;

typedef struct LogRecord {
    uint64_t sequence_number;
    LogSeverity severity;
    StringId diagnostic_code_id;
    StringView diagnostic_code_view;
    const LogField *fields;
    size_t field_count;
} LogRecord;

typedef struct LogSinkVTable {
    EngineResult (*write_record)(void *sink_state, const LogRecord *record);
    EngineResult (*flush)(void *sink_state);
    EngineResult (*destroy)(void *sink_state);
} LogSinkVTable;

typedef struct LogSink {
    const LogSinkVTable *vtable;
    void *state;
    bool owned_by_context;
} LogSink;

typedef struct LogContext LogContext;

ENGINE_NODISCARD EngineResult log_severity_parse(
    StringView severity_name,
    LogSeverity *out_severity);

StringView log_severity_name(LogSeverity severity);

LogField log_field_int64(StringView key, int64_t value);
LogField log_field_float64(StringView key, double value);
LogField log_field_bool(StringView key, bool value);
LogField log_field_string(StringView key, StringView value);

ENGINE_NODISCARD EngineResult log_context_create(
    Allocator *allocator,
    LogSeverity minimum_severity,
    LogContext **out_context);

ENGINE_NODISCARD EngineResult log_context_destroy(LogContext *context);

ENGINE_NODISCARD EngineResult log_context_set_minimum_severity(
    LogContext *context,
    LogSeverity minimum_severity);

LogSeverity log_context_minimum_severity(const LogContext *context);

ENGINE_NODISCARD EngineResult log_context_add_sink(
    LogContext *context,
    LogSink sink);

ENGINE_NODISCARD EngineResult log_context_intern_code(
    LogContext *context,
    StringView diagnostic_code,
    StringId *out_code_id);

ENGINE_NODISCARD EngineResult log_emit_by_id(
    LogContext *context,
    LogSeverity severity,
    StringId diagnostic_code_id,
    const LogField *fields,
    size_t field_count);

ENGINE_NODISCARD EngineResult log_emit_by_code(
    LogContext *context,
    LogSeverity severity,
    StringView diagnostic_code,
    const LogField *fields,
    size_t field_count);

ENGINE_NODISCARD EngineResult log_context_flush(LogContext *context);

uint64_t log_context_emitted_count(const LogContext *context);
uint64_t log_context_dropped_count(const LogContext *context);

#endif
