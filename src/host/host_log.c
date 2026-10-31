#include "host/host_log.h"
#include <string.h>
#include "core/core_defs.h"
#include "memory/memory_defs.h"

static EngineResult host_log_sink_write_record(
    void *sink_state,
    const LogRecord *record)
{
    HostLogSinkState *state = (HostLogSinkState *)sink_state;
    if (state == NULL || record == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (state->callback == NULL) {
        return ENGINE_RESULT_OK;
    }

    int32_t level = HOST_LOG_LEVEL_INFO;
    if (record->severity == LOG_SEVERITY_TRACE || record->severity == LOG_SEVERITY_DEBUG) {
        level = HOST_LOG_LEVEL_DEBUG;
    } else if (record->severity == LOG_SEVERITY_INFO) {
        level = HOST_LOG_LEVEL_INFO;
    } else if (record->severity == LOG_SEVERITY_WARN) {
        level = HOST_LOG_LEVEL_WARN;
    } else {
        level = HOST_LOG_LEVEL_ERROR;
    }

    char buffer[HOST_LOG_MSG_MAX];
    size_t copy_len = record->diagnostic_code_view.length_bytes;
    size_t max_copy = HOST_LOG_MSG_MAX - HOST_SZ_ONE;
    if (copy_len > max_copy) {
        copy_len = max_copy;
    }
    if (copy_len > HOST_SZ_ZERO && record->diagnostic_code_view.bytes != NULL) {
        memcpy(buffer, record->diagnostic_code_view.bytes, copy_len);
    }
    if (record->field_count > HOST_SZ_ZERO && record->fields != NULL &&
        record->fields[HOST_SZ_ZERO].type == LOG_FIELD_TYPE_STRING &&
        record->fields[HOST_SZ_ZERO].string_value.bytes != NULL &&
        copy_len + (size_t)HOST_U32_ONE + (size_t)HOST_U32_ONE < max_copy) {
        buffer[copy_len] = HOST_CHAR_COLON;
        copy_len += HOST_SZ_ONE;
        buffer[copy_len] = HOST_CHAR_SPACE;
        copy_len += HOST_SZ_ONE;
        size_t flen = record->fields[HOST_SZ_ZERO].string_value.length_bytes;
        if (copy_len + flen > max_copy) {
            flen = max_copy - copy_len;
        }
        memcpy(buffer + copy_len, record->fields[HOST_SZ_ZERO].string_value.bytes, flen);
        copy_len += flen;
    }
    buffer[copy_len] = HOST_CHAR_NULL;

    state->callback(level, buffer, state->user_data);
    return ENGINE_RESULT_OK;
}

static EngineResult host_log_sink_flush(void *sink_state)
{
    if (sink_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult host_log_sink_vtable_destroy(void *sink_state)
{
    HostLogSinkState *state = (HostLogSinkState *)sink_state;
    return host_log_sink_destroy(state);
}

static const LogSinkVTable s_host_log_sink_vtable = {
    host_log_sink_write_record,
    host_log_sink_flush,
    host_log_sink_vtable_destroy
};

EngineResult host_log_sink_create(
    Allocator *allocator,
    HostLogCallback callback,
    void *user_data,
    LogSink *out_sink,
    HostLogSinkState **out_state)
{
    if (allocator == NULL || out_sink == NULL || out_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_sink, HOST_MEMSET_ZERO, sizeof(LogSink));
    *out_state = NULL;

    HostLogSinkState *state = NULL;
    EngineResult res = allocator_alloc_zeroed(
        allocator,
        sizeof(HostLogSinkState),
        MEMORY_PTR_ALIGNMENT_BYTES,
        (void **)&state);
    if (engine_result_is_error(res)) {
        return res;
    }

    state->allocator = allocator;
    state->callback = callback;
    state->user_data = user_data;

    out_sink->vtable = &s_host_log_sink_vtable;
    out_sink->state = state;
    out_sink->owned_by_context = false;

    *out_state = state;
    return ENGINE_RESULT_OK;
}

EngineResult host_log_sink_destroy(HostLogSinkState *state)
{
    if (state == NULL) {
        return ENGINE_RESULT_OK;
    }
    Allocator *allocator = state->allocator;
    if (allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return allocator_free(allocator, state, sizeof(HostLogSinkState));
}

void host_log_sink_set_callback(
    HostLogSinkState *state,
    HostLogCallback callback,
    void *user_data)
{
    if (state != NULL) {
        state->callback = callback;
        state->user_data = user_data;
    }
}
