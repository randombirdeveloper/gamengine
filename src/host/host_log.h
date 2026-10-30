#ifndef HOST_HOST_LOG_H
#define HOST_HOST_LOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "host/host_defs.h"
#include "log/log_context.h"
#include "memory/allocator.h"

typedef void (*HostLogCallback)(
    int32_t level,
    const char *message,
    void *user_data);

typedef struct HostLogSinkState {
    Allocator *allocator;
    HostLogCallback callback;
    void *user_data;
} HostLogSinkState;

ENGINE_API ENGINE_NODISCARD EngineResult host_log_sink_create(
    Allocator *allocator,
    HostLogCallback callback,
    void *user_data,
    LogSink *out_sink,
    HostLogSinkState **out_state);

ENGINE_API EngineResult host_log_sink_destroy(
    HostLogSinkState *state);

ENGINE_API void host_log_sink_set_callback(
    HostLogSinkState *state,
    HostLogCallback callback,
    void *user_data);

#endif
