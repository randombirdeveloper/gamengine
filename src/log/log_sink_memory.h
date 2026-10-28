#ifndef LOG_LOG_SINK_MEMORY_H
#define LOG_LOG_SINK_MEMORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "log/log_context.h"
#include "log/log_defs.h"
#include "memory/allocator.h"

typedef struct LogMemoryField {
    char key_bytes[LOG_MAX_FIELD_NAME_BYTES];
    size_t key_length;
    LogFieldType type;
    int64_t int64_value;
    double float64_value;
    bool bool_value;
    char string_bytes[LOG_MAX_FIELD_STRING_BYTES];
    size_t string_length;
} LogMemoryField;

typedef struct LogMemoryEntry {
    uint64_t sequence_number;
    LogSeverity severity;
    StringId diagnostic_code_id;
    char code_bytes[LOG_MAX_CODE_BYTES];
    size_t code_length;
    LogMemoryField fields[LOG_MAX_RECORD_FIELDS];
    size_t field_count;
} LogMemoryEntry;

typedef struct LogMemorySink LogMemorySink;

ENGINE_NODISCARD EngineResult log_sink_memory_create(
    Allocator *allocator,
    size_t entry_capacity,
    LogMemorySink **out_sink);

ENGINE_NODISCARD EngineResult log_sink_memory_destroy(LogMemorySink *sink);

LogSink log_sink_memory_as_sink(LogMemorySink *sink, bool transfer_ownership);

void log_sink_memory_clear(LogMemorySink *sink);

size_t log_sink_memory_count(const LogMemorySink *sink);

size_t log_sink_memory_capacity(const LogMemorySink *sink);

const LogMemoryEntry *log_sink_memory_entry_at(
    const LogMemorySink *sink,
    size_t index);

StringView log_memory_entry_code_view(const LogMemoryEntry *entry);

#endif
