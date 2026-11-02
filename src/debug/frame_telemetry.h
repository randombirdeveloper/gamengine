#ifndef DEBUG_FRAME_TELEMETRY_H
#define DEBUG_FRAME_TELEMETRY_H

#include "vfs/vfs_context.h"

typedef struct FrameTelemetrySample {
    double interval_milliseconds;
    double work_milliseconds;
} FrameTelemetrySample;

typedef struct FrameTelemetry {
    Allocator *allocator;
    FrameTelemetrySample *samples;
    size_t capacity;
    size_t count;
} FrameTelemetry;

ENGINE_NODISCARD EngineResult frame_telemetry_init(FrameTelemetry *telemetry, Allocator *allocator, size_t capacity);
ENGINE_NODISCARD EngineResult frame_telemetry_record(FrameTelemetry *telemetry, double interval_ms, double work_ms);
ENGINE_NODISCARD EngineResult frame_telemetry_export(const FrameTelemetry *telemetry, VfsContext *vfs, StringView uri);
EngineResult frame_telemetry_cleanup(FrameTelemetry *telemetry);

#endif
