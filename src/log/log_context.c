#include "log/log_context.h"
#include "core/core_defs.h"
#include "log/log_defs.h"
#include "memory/memory_defs.h"

struct LogContext {
    Allocator *allocator;
    StringInternTable code_pool;
    bool has_code_pool;
    LogSeverity minimum_severity;
    LogSink sinks[LOG_MAX_SINKS];
    size_t sink_count;
    uint64_t next_sequence_number;
    uint64_t emitted_count;
    uint64_t dropped_count;
};

static bool is_valid_severity(LogSeverity severity)
{
    return severity >= LOG_SEVERITY_TRACE && severity <= LOG_SEVERITY_FATAL;
}

EngineResult log_severity_parse(StringView severity_name, LogSeverity *out_severity)
{
    if (out_severity == NULL || string_view_is_empty(severity_name)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (string_view_equals_cstr(severity_name, LOG_SEVERITY_NAME_TRACE)) {
        *out_severity = LOG_SEVERITY_TRACE;
        return ENGINE_RESULT_OK;
    }
    if (string_view_equals_cstr(severity_name, LOG_SEVERITY_NAME_DEBUG)) {
        *out_severity = LOG_SEVERITY_DEBUG;
        return ENGINE_RESULT_OK;
    }
    if (string_view_equals_cstr(severity_name, LOG_SEVERITY_NAME_INFO)) {
        *out_severity = LOG_SEVERITY_INFO;
        return ENGINE_RESULT_OK;
    }
    if (string_view_equals_cstr(severity_name, LOG_SEVERITY_NAME_WARN)) {
        *out_severity = LOG_SEVERITY_WARN;
        return ENGINE_RESULT_OK;
    }
    if (string_view_equals_cstr(severity_name, LOG_SEVERITY_NAME_ERROR)) {
        *out_severity = LOG_SEVERITY_ERROR;
        return ENGINE_RESULT_OK;
    }
    if (string_view_equals_cstr(severity_name, LOG_SEVERITY_NAME_FATAL)) {
        *out_severity = LOG_SEVERITY_FATAL;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
}

StringView log_severity_name(LogSeverity severity)
{
    switch (severity) {
        case LOG_SEVERITY_TRACE:
            return string_view_from_cstr(LOG_SEVERITY_NAME_TRACE);
        case LOG_SEVERITY_DEBUG:
            return string_view_from_cstr(LOG_SEVERITY_NAME_DEBUG);
        case LOG_SEVERITY_INFO:
            return string_view_from_cstr(LOG_SEVERITY_NAME_INFO);
        case LOG_SEVERITY_WARN:
            return string_view_from_cstr(LOG_SEVERITY_NAME_WARN);
        case LOG_SEVERITY_ERROR:
            return string_view_from_cstr(LOG_SEVERITY_NAME_ERROR);
        case LOG_SEVERITY_FATAL:
        default:
            return string_view_from_cstr(LOG_SEVERITY_NAME_FATAL);
    }
}

LogField log_field_int64(StringView key, int64_t value)
{
    LogField field = {0};
    field.key = key;
    field.type = LOG_FIELD_TYPE_INT64;
    field.int64_value = value;
    return field;
}

LogField log_field_float64(StringView key, double value)
{
    LogField field = {0};
    field.key = key;
    field.type = LOG_FIELD_TYPE_FLOAT64;
    field.float64_value = value;
    return field;
}

LogField log_field_bool(StringView key, bool value)
{
    LogField field = {0};
    field.key = key;
    field.type = LOG_FIELD_TYPE_BOOL;
    field.bool_value = value;
    return field;
}

LogField log_field_string(StringView key, StringView value)
{
    LogField field = {0};
    field.key = key;
    field.type = LOG_FIELD_TYPE_STRING;
    field.string_value = value;
    return field;
}

EngineResult log_context_create(
    Allocator *allocator, LogSeverity minimum_severity, LogContext **out_context)
{
    LogContext *context = NULL;
    StringInternConfig pool_config = {LOG_INTERN_INITIAL_CAPACITY, LOG_INTERN_PAGE_BYTES};
    EngineResult status = ENGINE_RESULT_OK;

    if (out_context != NULL) {
        *out_context = NULL;
    }
    if (allocator == NULL || out_context == NULL || !is_valid_severity(minimum_severity)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(LogContext), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&context);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    context->allocator = allocator;
    context->minimum_severity = minimum_severity;
    context->next_sequence_number = U64_ONE;
    status = string_intern_create(allocator, &pool_config, &context->code_pool);
    context->has_code_pool = (status == ENGINE_RESULT_OK);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(log_context_destroy(context));
        return status;
    }
    *out_context = context;
    return ENGINE_RESULT_OK;
}

EngineResult log_context_destroy(LogContext *context)
{
    Allocator *allocator = NULL;
    if (context == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = context->allocator;
    for (size_t idx = INDEX_FIRST; idx < context->sink_count; idx += INDEX_STEP) {
        LogSink *sink = &context->sinks[idx];
        if (sink->owned_by_context && sink->vtable != NULL && sink->vtable->destroy != NULL) {
            engine_result_ignore(sink->vtable->destroy(sink->state));
        }
    }
    if (context->has_code_pool) {
        engine_result_ignore(string_intern_destroy(&context->code_pool));
    }
    return allocator_free(allocator, context, sizeof(LogContext));
}

EngineResult log_context_set_minimum_severity(LogContext *context, LogSeverity minimum_severity)
{
    if (context == NULL || !is_valid_severity(minimum_severity)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    context->minimum_severity = minimum_severity;
    return ENGINE_RESULT_OK;
}

LogSeverity log_context_minimum_severity(const LogContext *context)
{
    return (context != NULL) ? context->minimum_severity : LOG_SEVERITY_INFO;
}

EngineResult log_context_add_sink(LogContext *context, LogSink sink)
{
    if (context == NULL || sink.vtable == NULL || sink.vtable->write_record == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (context->sink_count >= LOG_MAX_SINKS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    context->sinks[context->sink_count] = sink;
    context->sink_count += SIZE_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult log_context_intern_code(
    LogContext *context, StringView diagnostic_code, StringId *out_code_id)
{
    if (context == NULL || out_code_id == NULL || string_view_is_empty(diagnostic_code)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return string_intern_view(&context->code_pool, diagnostic_code, out_code_id);
}

static EngineResult validate_fields(const LogField *fields, size_t field_count)
{
    if (field_count > LOG_MAX_RECORD_FIELDS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (field_count > SIZE_ZERO && fields == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t idx = INDEX_FIRST; idx < field_count; idx += INDEX_STEP) {
        if (string_view_is_empty(fields[idx].key) ||
            fields[idx].type < LOG_FIELD_TYPE_INT64 ||
            fields[idx].type > LOG_FIELD_TYPE_STRING) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult log_emit_by_id(
    LogContext *context, LogSeverity severity, StringId diagnostic_code_id,
    const LogField *fields, size_t field_count)
{
    StringView code_view = {0};
    LogRecord record = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (context == NULL || !is_valid_severity(severity) || diagnostic_code_id == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = validate_fields(fields, field_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = string_intern_resolve_view(&context->code_pool, diagnostic_code_id, &code_view);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (severity < context->minimum_severity) {
        context->dropped_count += U64_ONE;
        return ENGINE_RESULT_OK;
    }
    record.sequence_number = context->next_sequence_number;
    record.severity = severity;
    record.diagnostic_code_id = diagnostic_code_id;
    record.diagnostic_code_view = code_view;
    record.fields = fields;
    record.field_count = field_count;
    context->next_sequence_number += U64_ONE;
    context->emitted_count += U64_ONE;

    for (size_t idx = INDEX_FIRST; idx < context->sink_count; idx += INDEX_STEP) {
        EngineResult sink_status = context->sinks[idx].vtable->write_record(context->sinks[idx].state, &record);
        if (sink_status != ENGINE_RESULT_OK && status == ENGINE_RESULT_OK) {
            status = sink_status;
        }
    }
    return status;
}

EngineResult log_emit_by_code(
    LogContext *context, LogSeverity severity, StringView diagnostic_code,
    const LogField *fields, size_t field_count)
{
    StringId code_id = U32_ZERO;
    EngineResult status = log_context_intern_code(context, diagnostic_code, &code_id);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return log_emit_by_id(context, severity, code_id, fields, field_count);
}

EngineResult log_context_flush(LogContext *context)
{
    EngineResult first_error = ENGINE_RESULT_OK;
    if (context == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t idx = INDEX_FIRST; idx < context->sink_count; idx += INDEX_STEP) {
        if (context->sinks[idx].vtable->flush != NULL) {
            EngineResult status = context->sinks[idx].vtable->flush(context->sinks[idx].state);
            if (status != ENGINE_RESULT_OK && first_error == ENGINE_RESULT_OK) {
                first_error = status;
            }
        }
    }
    return first_error;
}

uint64_t log_context_emitted_count(const LogContext *context)
{
    return (context != NULL) ? context->emitted_count : U64_ZERO;
}

uint64_t log_context_dropped_count(const LogContext *context)
{
    return (context != NULL) ? context->dropped_count : U64_ZERO;
}
