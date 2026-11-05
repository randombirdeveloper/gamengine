#include "debug/frame_telemetry.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "debug/frame_telemetry_defs.h"

EngineResult frame_telemetry_init(FrameTelemetry *telemetry, Allocator *allocator, size_t capacity)
{
    if (telemetry == NULL || allocator == NULL || capacity == SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(telemetry, BYTE_ZERO, sizeof(*telemetry));
    size_t bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(capacity, sizeof(FrameTelemetrySample), &bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = allocator_alloc(allocator, bytes, _Alignof(FrameTelemetrySample), (void **)&telemetry->samples);
    if (status == ENGINE_RESULT_OK) {
        telemetry->allocator = allocator;
        telemetry->capacity = capacity;
    }
    return status;
}

EngineResult frame_telemetry_record(FrameTelemetry *telemetry, double interval_ms, double work_ms)
{
    return frame_telemetry_record_detailed(telemetry, interval_ms, work_ms, DOUBLE_ZERO, DOUBLE_ZERO, DOUBLE_ZERO, DOUBLE_ZERO, U32_ZERO, U32_ZERO, U64_ZERO);
}

EngineResult frame_telemetry_record_detailed(
    FrameTelemetry *telemetry,
    double interval_ms,
    double work_ms,
    double sim_ms,
    double anim_ms,
    double vfx_ms,
    double ui_ms,
    uint32_t draw_calls,
    uint32_t upload_bytes,
    uint64_t active_alloc_bytes)
{
    if (telemetry == NULL || telemetry->samples == NULL || !isfinite(interval_ms) || !isfinite(work_ms) ||
        interval_ms < DOUBLE_ZERO || work_ms < DOUBLE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (telemetry->count >= telemetry->capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    telemetry->samples[telemetry->count] = (FrameTelemetrySample){
        interval_ms, work_ms, sim_ms, anim_ms, vfx_ms, ui_ms, draw_calls, upload_bytes, active_alloc_bytes
    };
    telemetry->count += INDEX_STEP;
    return ENGINE_RESULT_OK;
}

EngineResult frame_telemetry_export(const FrameTelemetry *telemetry, VfsContext *vfs, StringView uri)
{
    if (telemetry == NULL || telemetry->allocator == NULL || telemetry->samples == NULL || vfs == NULL || string_view_is_empty(uri)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(telemetry->count + INDEX_STEP, FRAME_TELEMETRY_ROW_CAPACITY, &bytes);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    char *output = NULL;
    status = allocator_alloc(telemetry->allocator, bytes, _Alignof(char), (void **)&output);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    size_t offset = sizeof(FRAME_TELEMETRY_HEADER) - INDEX_STEP;
    memcpy(output, FRAME_TELEMETRY_HEADER, offset);
    for (size_t index = INDEX_FIRST; index < telemetry->count; index += INDEX_STEP) {
        int written = snprintf(output + offset, bytes - offset, FRAME_TELEMETRY_ROW, index,
            telemetry->samples[index].interval_milliseconds,
            telemetry->samples[index].work_milliseconds,
            telemetry->samples[index].sim_ms,
            telemetry->samples[index].anim_ms,
            telemetry->samples[index].vfx_ms,
            telemetry->samples[index].ui_ms,
            telemetry->samples[index].draw_calls,
            telemetry->samples[index].upload_bytes,
            (unsigned long long)telemetry->samples[index].active_alloc_bytes);
        if (written < I32_ZERO || (size_t)written >= bytes - offset) {
            status = ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
            break;
        }
        offset += (size_t)written;
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(vfs, uri, (ByteSpan){(const uint8_t *)output, offset});
    }
    engine_result_ignore(allocator_free(telemetry->allocator, output, bytes));
    return status;
}

EngineResult frame_telemetry_cleanup(FrameTelemetry *telemetry)
{
    if (telemetry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = ENGINE_RESULT_OK;
    if (telemetry->samples != NULL) {
        status = allocator_free(telemetry->allocator, telemetry->samples, telemetry->capacity * sizeof(FrameTelemetrySample));
    }
    memset(telemetry, BYTE_ZERO, sizeof(*telemetry));
    return status;
}
