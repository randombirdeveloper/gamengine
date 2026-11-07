#ifndef DEBUG_FRAME_TELEMETRY_H
#define DEBUG_FRAME_TELEMETRY_H

#include "vfs/vfs_context.h"

typedef struct FrameTelemetryRecord {
    double interval_milliseconds;
    double work_milliseconds;
    double sim_ms;
    double anim_ms;
    double vfx_ms;
    double ui_ms;
    uint32_t draw_calls;
    uint32_t upload_bytes;
    uint64_t active_alloc_bytes;
} FrameTelemetryRecord;

typedef struct FrameTelemetry {
    Allocator *allocator;
    FrameTelemetryRecord *samples;
    size_t capacity;
    size_t count;
} FrameTelemetry;

ENGINE_NODISCARD EngineResult frame_telemetry_init(FrameTelemetry *telemetry, Allocator *allocator, size_t capacity);
ENGINE_NODISCARD EngineResult frame_telemetry_record(FrameTelemetry *telemetry, double interval_ms, double work_ms);
ENGINE_NODISCARD EngineResult frame_telemetry_record_detailed(
    FrameTelemetry *telemetry,
    double interval_ms,
    double work_ms,
    double sim_ms,
    double anim_ms,
    double vfx_ms,
    double ui_ms,
    uint32_t draw_calls,
    uint32_t upload_bytes,
    uint64_t active_alloc_bytes);
ENGINE_NODISCARD EngineResult frame_telemetry_export(const FrameTelemetry *telemetry, VfsContext *vfs, StringView uri);
EngineResult frame_telemetry_cleanup(FrameTelemetry *telemetry);

#endif
