#include "debug/telemetry_tracker.h"
#include <string.h>

ENGINE_NODISCARD EngineResult telemetry_tracker_init(
    TelemetryTracker *tracker,
    const TelemetryBudgetConfig *budget_opt)
{
    if (tracker == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(tracker, (int)TELEMETRY_U32_ZERO, sizeof(TelemetryTracker));

    if (budget_opt != NULL) {
        tracker->budget = *budget_opt;
    } else {
        tracker->budget.max_frame_ms = TELEMETRY_DEFAULT_BUDGET_MS;
        tracker->budget.max_draw_calls = TELEMETRY_DEFAULT_DRAW_CALL_BUDGET;
        tracker->budget.max_arena_bytes = TELEMETRY_DEFAULT_ARENA_BUDGET;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult telemetry_tracker_begin_frame(
    TelemetryTracker *tracker,
    uint64_t frame_index)
{
    if (tracker == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(&tracker->current_frame, (int)TELEMETRY_U32_ZERO, sizeof(FrameTelemetrySample));
    tracker->current_frame.frame_index = frame_index;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult telemetry_tracker_record_phase(
    TelemetryTracker *tracker,
    TelemetryPhase phase,
    float duration_ms)
{
    if (tracker == NULL || (uint32_t)phase >= TELEMETRY_PHASE_COUNT || duration_ms < TELEMETRY_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    tracker->current_frame.phase_ms[(uint32_t)phase] = duration_ms;
    tracker->current_frame.total_frame_ms += duration_ms;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult telemetry_tracker_record_memory(
    TelemetryTracker *tracker,
    size_t permanent_bytes,
    size_t scene_bytes,
    size_t frame_bytes)
{
    if (tracker == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    tracker->current_frame.permanent_arena_bytes = permanent_bytes;
    tracker->current_frame.scene_arena_bytes = scene_bytes;
    tracker->current_frame.frame_arena_bytes = frame_bytes;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult telemetry_tracker_record_render_stats(
    TelemetryTracker *tracker,
    uint32_t draw_calls,
    uint32_t culled_items,
    uint32_t rendered_items)
{
    if (tracker == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    tracker->current_frame.draw_calls = draw_calls;
    tracker->current_frame.culled_items = culled_items;
    tracker->current_frame.rendered_items = rendered_items;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult telemetry_tracker_record_sim_stats(
    TelemetryTracker *tracker,
    uint32_t active_entities,
    uint32_t physics_contacts,
    uint32_t missing_i18n_keys)
{
    if (tracker == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    tracker->current_frame.active_entities = active_entities;
    tracker->current_frame.physics_contacts = physics_contacts;
    tracker->current_frame.missing_i18n_keys = missing_i18n_keys;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult telemetry_tracker_end_frame(
    TelemetryTracker *tracker)
{
    if (tracker == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    tracker->samples[tracker->write_index] = tracker->current_frame;
    tracker->write_index = (tracker->write_index + TELEMETRY_U32_ONE) % TELEMETRY_RING_CAPACITY;
    if (tracker->sample_count < TELEMETRY_RING_CAPACITY) {
        tracker->sample_count++;
    }
    tracker->total_frames++;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult telemetry_tracker_get_latest(
    const TelemetryTracker *tracker,
    FrameTelemetrySample *out_sample)
{
    if (tracker == NULL || out_sample == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (tracker->sample_count == TELEMETRY_U32_ZERO) return ENGINE_RESULT_ERR_NOT_FOUND;

    uint32_t latest_idx = (tracker->write_index + TELEMETRY_RING_CAPACITY - TELEMETRY_U32_ONE) % TELEMETRY_RING_CAPACITY;
    *out_sample = tracker->samples[latest_idx];
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult telemetry_tracker_compute_stats(
    const TelemetryTracker *tracker,
    TelemetryStats *out_stats)
{
    if (tracker == NULL || out_stats == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(out_stats, (int)TELEMETRY_U32_ZERO, sizeof(TelemetryStats));
    if (tracker->sample_count == TELEMETRY_U32_ZERO) return ENGINE_RESULT_OK;

    float min_time = TELEMETRY_FLOAT_HUGE;
    float max_time = TELEMETRY_FLOAT_ZERO;
    float sum_time = TELEMETRY_FLOAT_ZERO;
    float sum_phase[TELEMETRY_PHASE_COUNT] = {TELEMETRY_FLOAT_ZERO};
    uint64_t sum_draws = TELEMETRY_U32_ZERO;
    uint32_t max_draws = TELEMETRY_U32_ZERO;
    size_t peak_arena = TELEMETRY_U32_ZERO;

    for (uint32_t i = TELEMETRY_U32_ZERO; i < tracker->sample_count; ++i) {
        const FrameTelemetrySample *s = &tracker->samples[i];
        if (s->total_frame_ms < min_time) min_time = s->total_frame_ms;
        if (s->total_frame_ms > max_time) max_time = s->total_frame_ms;
        sum_time += s->total_frame_ms;

        for (uint32_t p = TELEMETRY_U32_ZERO; p < TELEMETRY_PHASE_COUNT; ++p) {
            sum_phase[p] += s->phase_ms[p];
        }

        sum_draws += s->draw_calls;
        if (s->draw_calls > max_draws) max_draws = s->draw_calls;
        if (s->frame_arena_bytes > peak_arena) peak_arena = s->frame_arena_bytes;
    }

    float count_f = (float)tracker->sample_count;
    out_stats->avg_frame_ms = sum_time / count_f;
    out_stats->min_frame_ms = min_time;
    out_stats->max_frame_ms = max_time;
    for (uint32_t p = TELEMETRY_U32_ZERO; p < TELEMETRY_PHASE_COUNT; ++p) {
        out_stats->avg_phase_ms[p] = sum_phase[p] / count_f;
    }

    out_stats->avg_draw_calls = (uint32_t)(sum_draws / tracker->sample_count);
    out_stats->max_draw_calls = max_draws;
    out_stats->peak_frame_arena_bytes = peak_arena;
    out_stats->total_frames_recorded = (uint32_t)tracker->total_frames;

    out_stats->frame_budget_exceeded = (out_stats->max_frame_ms > tracker->budget.max_frame_ms);
    out_stats->draw_budget_exceeded = (out_stats->max_draw_calls > tracker->budget.max_draw_calls);
    out_stats->arena_budget_exceeded = (out_stats->peak_frame_arena_bytes > tracker->budget.max_arena_bytes);

    return ENGINE_RESULT_OK;
}
