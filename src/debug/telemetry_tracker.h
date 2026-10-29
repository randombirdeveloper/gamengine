#ifndef DEBUG_TELEMETRY_TRACKER_H
#define DEBUG_TELEMETRY_TRACKER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "debug/debug_defs.h"

typedef struct TelemetryTracker {
    FrameTelemetrySample samples[TELEMETRY_RING_CAPACITY];
    uint32_t write_index;
    uint32_t sample_count;
    uint64_t total_frames;
    TelemetryBudgetConfig budget;
    FrameTelemetrySample current_frame;
} TelemetryTracker;

ENGINE_NODISCARD EngineResult telemetry_tracker_init(
    TelemetryTracker *tracker,
    const TelemetryBudgetConfig *budget_opt);

ENGINE_NODISCARD EngineResult telemetry_tracker_begin_frame(
    TelemetryTracker *tracker,
    uint64_t frame_index);

ENGINE_NODISCARD EngineResult telemetry_tracker_record_phase(
    TelemetryTracker *tracker,
    TelemetryPhase phase,
    float duration_ms);

ENGINE_NODISCARD EngineResult telemetry_tracker_record_memory(
    TelemetryTracker *tracker,
    size_t permanent_bytes,
    size_t scene_bytes,
    size_t frame_bytes);

ENGINE_NODISCARD EngineResult telemetry_tracker_record_render_stats(
    TelemetryTracker *tracker,
    uint32_t draw_calls,
    uint32_t culled_items,
    uint32_t rendered_items);

ENGINE_NODISCARD EngineResult telemetry_tracker_record_sim_stats(
    TelemetryTracker *tracker,
    uint32_t active_entities,
    uint32_t physics_contacts,
    uint32_t missing_i18n_keys);

ENGINE_NODISCARD EngineResult telemetry_tracker_end_frame(
    TelemetryTracker *tracker);

ENGINE_NODISCARD EngineResult telemetry_tracker_get_latest(
    const TelemetryTracker *tracker,
    FrameTelemetrySample *out_sample);

ENGINE_NODISCARD EngineResult telemetry_tracker_compute_stats(
    const TelemetryTracker *tracker,
    TelemetryStats *out_stats);

#endif
