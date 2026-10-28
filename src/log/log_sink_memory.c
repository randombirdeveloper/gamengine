#include "log/log_sink_memory.h"
#include <string.h>
#include "containers/ring_buffer.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

struct LogMemorySink {
    Allocator *allocator;
    RingBuffer entries;
};

static void copy_clamped_view(
    StringView source, char *dest_bytes, size_t buffer_capacity, size_t *out_length)
{
    size_t max_copy = (buffer_capacity > SIZE_ZERO) ? (buffer_capacity - SIZE_ONE) : SIZE_ZERO;
    size_t copy_length = (source.length_bytes < max_copy) ? source.length_bytes : max_copy;
    if (copy_length > SIZE_ZERO && source.bytes != NULL) {
        memcpy(dest_bytes, source.bytes, copy_length);
    }
    if (buffer_capacity > SIZE_ZERO) {
        dest_bytes[copy_length] = CHAR_NULL_TERMINATOR;
    }
    *out_length = copy_length;
}

static EngineResult memory_sink_write_record(void *sink_state, const LogRecord *record)
{
    LogMemorySink *sink = (LogMemorySink *)sink_state;
    LogMemoryEntry snapshot = {0};
    size_t clamped_fields = SIZE_ZERO;

    if (sink == NULL || record == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    snapshot.sequence_number = record->sequence_number;
    snapshot.severity = record->severity;
    snapshot.diagnostic_code_id = record->diagnostic_code_id;
    copy_clamped_view(
        record->diagnostic_code_view, snapshot.code_bytes, sizeof(snapshot.code_bytes), &snapshot.code_length);

    clamped_fields = (record->field_count <= LOG_MAX_RECORD_FIELDS) ? record->field_count : LOG_MAX_RECORD_FIELDS;
    snapshot.field_count = clamped_fields;
    for (size_t idx = INDEX_FIRST; idx < clamped_fields; idx += INDEX_STEP) {
        const LogField *src = &record->fields[idx];
        LogMemoryField *dst = &snapshot.fields[idx];
        copy_clamped_view(src->key, dst->key_bytes, sizeof(dst->key_bytes), &dst->key_length);
        dst->type = src->type;
        dst->int64_value = src->int64_value;
        dst->float64_value = src->float64_value;
        dst->bool_value = src->bool_value;
        if (src->type == LOG_FIELD_TYPE_STRING) {
            copy_clamped_view(
                src->string_value, dst->string_bytes, sizeof(dst->string_bytes), &dst->string_length);
        }
    }
    return ring_buffer_push_overwrite(&sink->entries, &snapshot);
}

static EngineResult memory_sink_flush(void *sink_state)
{
    return (sink_state != NULL) ? ENGINE_RESULT_OK : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}

static EngineResult memory_sink_vtable_destroy(void *sink_state)
{
    return log_sink_memory_destroy((LogMemorySink *)sink_state);
}

static const LogSinkVTable MEMORY_SINK_VTABLE = {
    memory_sink_write_record,
    memory_sink_flush,
    memory_sink_vtable_destroy};

EngineResult log_sink_memory_create(
    Allocator *allocator, size_t entry_capacity, LogMemorySink **out_sink)
{
    LogMemorySink *sink = NULL;
    RingBufferConfig ring_config = {sizeof(LogMemoryEntry), MEMORY_PTR_ALIGNMENT_BYTES, entry_capacity};
    EngineResult status = ENGINE_RESULT_OK;

    if (out_sink != NULL) {
        *out_sink = NULL;
    }
    if (allocator == NULL || out_sink == NULL || entry_capacity == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(LogMemorySink), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&sink);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    sink->allocator = allocator;
    status = ring_buffer_create(allocator, &ring_config, &sink->entries);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, sink, sizeof(LogMemorySink)));
        return status;
    }
    *out_sink = sink;
    return ENGINE_RESULT_OK;
}

EngineResult log_sink_memory_destroy(LogMemorySink *sink)
{
    Allocator *allocator = NULL;
    if (sink == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = sink->allocator;
    engine_result_ignore(ring_buffer_destroy(&sink->entries));
    return allocator_free(allocator, sink, sizeof(LogMemorySink));
}

LogSink log_sink_memory_as_sink(LogMemorySink *sink, bool transfer_ownership)
{
    LogSink handle = {0};
    if (sink != NULL) {
        handle.vtable = &MEMORY_SINK_VTABLE;
        handle.state = sink;
        handle.owned_by_context = transfer_ownership;
    }
    return handle;
}

void log_sink_memory_clear(LogMemorySink *sink)
{
    if (sink != NULL) {
        ring_buffer_clear(&sink->entries);
    }
}

size_t log_sink_memory_count(const LogMemorySink *sink)
{
    return (sink != NULL) ? ring_buffer_count(&sink->entries) : SIZE_ZERO;
}

size_t log_sink_memory_capacity(const LogMemorySink *sink)
{
    return (sink != NULL) ? ring_buffer_capacity(&sink->entries) : SIZE_ZERO;
}

const LogMemoryEntry *log_sink_memory_entry_at(const LogMemorySink *sink, size_t index)
{
    if (sink == NULL || index >= ring_buffer_count(&sink->entries)) {
        return NULL;
    }
    return (const LogMemoryEntry *)ring_buffer_at_offset_const(&sink->entries, index);
}

StringView log_memory_entry_code_view(const LogMemoryEntry *entry)
{
    return (entry != NULL) ? string_view_from_parts(entry->code_bytes, entry->code_length) : string_view_empty();
}
