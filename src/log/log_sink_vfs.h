#ifndef LOG_LOG_SINK_VFS_H
#define LOG_LOG_SINK_VFS_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "log/log_context.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct LogVfsSink LogVfsSink;

ENGINE_NODISCARD EngineResult log_sink_vfs_create(
    Allocator *allocator,
    VfsContext *vfs,
    StringView output_uri,
    bool auto_flush_on_emit,
    LogVfsSink **out_sink);

ENGINE_NODISCARD EngineResult log_sink_vfs_destroy(LogVfsSink *sink);

LogSink log_sink_vfs_as_sink(LogVfsSink *sink, bool transfer_ownership);

ENGINE_NODISCARD EngineResult log_sink_vfs_flush(LogVfsSink *sink);

StringView log_sink_vfs_buffered_text(const LogVfsSink *sink);

#endif
