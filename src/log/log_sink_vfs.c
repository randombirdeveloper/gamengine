#include "log/log_sink_vfs.h"
#include <math.h>
#include <string.h>
#include "config/config_number.h"
#include "core/core_defs.h"
#include "log/log_defs.h"
#include "memory/memory_defs.h"

struct LogVfsSink {
    Allocator *allocator;
    VfsContext *vfs;
    char uri_bytes[LOG_VFS_MAX_URI_BYTES];
    size_t uri_length;
    bool auto_flush_on_emit;
    uint8_t *buffer_bytes;
    size_t used_bytes;
    size_t capacity_bytes;
};

static EngineResult ensure_buffer_capacity(LogVfsSink *sink, size_t additional_bytes)
{
    size_t required = SIZE_ZERO;
    size_t new_capacity = sink->capacity_bytes;
    uint8_t *new_buffer = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (additional_bytes > (SIZE_MAX - sink->used_bytes)) {
        return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
    }
    required = sink->used_bytes + additional_bytes;
    if (required <= sink->capacity_bytes) {
        return ENGINE_RESULT_OK;
    }
    if (new_capacity == SIZE_ZERO) {
        new_capacity = LOG_VFS_INITIAL_BUFFER_BYTES;
    }
    while (new_capacity < required) {
        if (new_capacity > (SIZE_MAX / LOG_VFS_GROWTH_MULTIPLIER)) {
            new_capacity = required;
            break;
        }
        new_capacity *= LOG_VFS_GROWTH_MULTIPLIER;
    }
    status = allocator_alloc(sink->allocator, new_capacity, MEMORY_MIN_ALIGNMENT_BYTES, (void **)&new_buffer);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (sink->used_bytes > SIZE_ZERO && sink->buffer_bytes != NULL) {
        memcpy(new_buffer, sink->buffer_bytes, sink->used_bytes);
    }
    if (sink->buffer_bytes != NULL) {
        engine_result_ignore(allocator_free(sink->allocator, sink->buffer_bytes, sink->capacity_bytes));
    }
    sink->buffer_bytes = new_buffer;
    sink->capacity_bytes = new_capacity;
    return ENGINE_RESULT_OK;
}

static EngineResult append_view(LogVfsSink *sink, StringView text)
{
    EngineResult status = ENGINE_RESULT_OK;
    if (text.length_bytes == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    status = ensure_buffer_capacity(sink, text.length_bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    memcpy(sink->buffer_bytes + sink->used_bytes, text.bytes, text.length_bytes);
    sink->used_bytes += text.length_bytes;
    return ENGINE_RESULT_OK;
}

static EngineResult append_char(LogVfsSink *sink, char ch)
{
    return append_view(sink, string_view_from_parts(&ch, SIZE_ONE));
}

static EngineResult append_int64(LogVfsSink *sink, int64_t value)
{
    char num_buf[LOG_INT64_FMT_BUF_BYTES] = {0};
    size_t num_len = SIZE_ZERO;
    EngineResult status = config_format_int64(value, num_buf, sizeof(num_buf), &num_len);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return append_view(sink, string_view_from_parts(num_buf, num_len));
}

static EngineResult append_float64(LogVfsSink *sink, double value)
{
    double abs_val = value;
    int64_t whole_part = LOG_INT64_ZERO;
    int64_t frac_scaled = LOG_INT64_ZERO;
    char frac_digits[LOG_FLOAT_FRAC_DIGITS] = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (isnan(value) || isinf(value) || fabs(value) > LOG_FLOAT_MAX_SAFE) {
        return append_view(sink, string_view_from_cstr(LOG_NAN_TOKEN));
    }
    if (value < LOG_FLOAT_ZERO) {
        status = append_char(sink, LOG_CHAR_MINUS);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        abs_val = -value;
    }
    whole_part = (int64_t)abs_val;
    frac_scaled = (int64_t)(((abs_val - (double)whole_part) * (double)LOG_FLOAT_FRAC_SCALE_I64) + LOG_FLOAT_ROUND_BIAS);
    if (frac_scaled >= LOG_FLOAT_FRAC_SCALE_I64) {
        whole_part += (int64_t)SIZE_ONE;
        frac_scaled -= LOG_FLOAT_FRAC_SCALE_I64;
    }
    status = append_int64(sink, whole_part);
    if (status == ENGINE_RESULT_OK) {
        status = append_char(sink, LOG_CHAR_DOT);
    }
    for (size_t idx = LOG_FLOAT_FRAC_DIGITS; idx > SIZE_ZERO; idx -= SIZE_ONE) {
        frac_digits[idx - SIZE_ONE] = (char)(LOG_CHAR_ZERO + (frac_scaled % LOG_FLOAT_DECIMAL_BASE));
        frac_scaled /= LOG_FLOAT_DECIMAL_BASE;
    }
    return (status == ENGINE_RESULT_OK)
               ? append_view(sink, string_view_from_parts(frac_digits, LOG_FLOAT_FRAC_DIGITS))
               : status;
}

static EngineResult append_field(LogVfsSink *sink, const LogField *field)
{
    EngineResult status = append_char(sink, LOG_CHAR_SPACE);
    if (status == ENGINE_RESULT_OK) {
        status = append_view(sink, field->key);
    }
    if (status == ENGINE_RESULT_OK) {
        status = append_char(sink, LOG_CHAR_EQUALS);
    }
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (field->type == LOG_FIELD_TYPE_INT64) {
        return append_int64(sink, field->int64_value);
    }
    if (field->type == LOG_FIELD_TYPE_FLOAT64) {
        return append_float64(sink, field->float64_value);
    }
    if (field->type == LOG_FIELD_TYPE_BOOL) {
        return append_view(
            sink, string_view_from_cstr(field->bool_value ? LOG_BOOL_TRUE_TOKEN : LOG_BOOL_FALSE_TOKEN));
    }
    status = append_char(sink, LOG_CHAR_QUOTE);
    if (status == ENGINE_RESULT_OK) {
        status = append_view(sink, field->string_value);
    }
    return (status == ENGINE_RESULT_OK) ? append_char(sink, LOG_CHAR_QUOTE) : status;
}

static EngineResult vfs_sink_write_record(void *sink_state, const LogRecord *record)
{
    LogVfsSink *sink = (LogVfsSink *)sink_state;
    size_t rollback_offset = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (sink == NULL || record == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    rollback_offset = sink->used_bytes;
    status = append_view(sink, string_view_from_cstr(LOG_KEY_SEQ));
    if (status == ENGINE_RESULT_OK) {
        status = append_int64(sink, (int64_t)record->sequence_number);
    }
    if (status == ENGINE_RESULT_OK) {
        status = append_view(sink, string_view_from_cstr(LOG_KEY_LEVEL));
    }
    if (status == ENGINE_RESULT_OK) {
        status = append_view(sink, log_severity_name(record->severity));
    }
    if (status == ENGINE_RESULT_OK) {
        status = append_view(sink, string_view_from_cstr(LOG_KEY_CODE));
    }
    if (status == ENGINE_RESULT_OK) {
        status = append_view(sink, record->diagnostic_code_view);
    }
    for (size_t idx = INDEX_FIRST; status == ENGINE_RESULT_OK && idx < record->field_count; idx += INDEX_STEP) {
        status = append_field(sink, &record->fields[idx]);
    }
    if (status == ENGINE_RESULT_OK) {
        status = append_char(sink, LOG_CHAR_NEWLINE);
    }
    if (status != ENGINE_RESULT_OK) {
        sink->used_bytes = rollback_offset;
        return status;
    }
    return sink->auto_flush_on_emit ? log_sink_vfs_flush(sink) : ENGINE_RESULT_OK;
}

static EngineResult vfs_sink_vtable_flush(void *sink_state)
{
    return log_sink_vfs_flush((LogVfsSink *)sink_state);
}

static EngineResult vfs_sink_vtable_destroy(void *sink_state)
{
    return log_sink_vfs_destroy((LogVfsSink *)sink_state);
}

static const LogSinkVTable VFS_SINK_VTABLE = {
    vfs_sink_write_record,
    vfs_sink_vtable_flush,
    vfs_sink_vtable_destroy};

EngineResult log_sink_vfs_create(
    Allocator *allocator, VfsContext *vfs, StringView output_uri,
    bool auto_flush_on_emit, LogVfsSink **out_sink)
{
    LogVfsSink *sink = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (out_sink != NULL) {
        *out_sink = NULL;
    }
    if (allocator == NULL || vfs == NULL || out_sink == NULL || string_view_is_empty(output_uri)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (output_uri.length_bytes >= LOG_VFS_MAX_URI_BYTES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(LogVfsSink), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&sink);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    sink->allocator = allocator;
    sink->vfs = vfs;
    memcpy(sink->uri_bytes, output_uri.bytes, output_uri.length_bytes);
    sink->uri_length = output_uri.length_bytes;
    sink->auto_flush_on_emit = auto_flush_on_emit;
    status = ensure_buffer_capacity(sink, LOG_VFS_INITIAL_BUFFER_BYTES);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(log_sink_vfs_destroy(sink));
        return status;
    }
    *out_sink = sink;
    return ENGINE_RESULT_OK;
}

EngineResult log_sink_vfs_destroy(LogVfsSink *sink)
{
    Allocator *allocator = NULL;
    if (sink == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = sink->allocator;
    if (sink->buffer_bytes != NULL) {
        engine_result_ignore(allocator_free(allocator, sink->buffer_bytes, sink->capacity_bytes));
    }
    return allocator_free(allocator, sink, sizeof(LogVfsSink));
}

LogSink log_sink_vfs_as_sink(LogVfsSink *sink, bool transfer_ownership)
{
    LogSink handle = {0};
    if (sink != NULL) {
        handle.vtable = &VFS_SINK_VTABLE;
        handle.state = sink;
        handle.owned_by_context = transfer_ownership;
    }
    return handle;
}

EngineResult log_sink_vfs_flush(LogVfsSink *sink)
{
    if (sink == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return vfs_context_write_atomic(
        sink->vfs,
        string_view_from_parts(sink->uri_bytes, sink->uri_length),
        byte_span_from_parts(sink->buffer_bytes, sink->used_bytes));
}

StringView log_sink_vfs_buffered_text(const LogVfsSink *sink)
{
    if (sink == NULL || sink->used_bytes == SIZE_ZERO) {
        return string_view_empty();
    }
    return string_view_from_parts((const char *)sink->buffer_bytes, sink->used_bytes);
}
