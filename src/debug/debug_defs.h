#ifndef DEBUG_DEBUG_DEFS_H
#define DEBUG_DEBUG_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"

#define TELEMETRY_RING_CAPACITY (128U)
#define TELEMETRY_PHASE_COUNT (8U)
#define TELEMETRY_DEFAULT_BUDGET_MS (16.666667f)
#define TELEMETRY_DEFAULT_DRAW_CALL_BUDGET (100U)
#define TELEMETRY_DEFAULT_ARENA_BUDGET (33554432U)

#define TELEMETRY_U32_ZERO (0U)
#define TELEMETRY_U32_ONE (1U)
#define TELEMETRY_FLOAT_ZERO (0.0f)
#define TELEMETRY_FLOAT_ONE (1.0f)
#define TELEMETRY_FLOAT_HUGE (1e30f)
#define TELEMETRY_EPSILON (1e-5f)
#define TELEMETRY_MILLIS_PER_SEC (1000.0f)

#define DEBUG_LOCALE_KEY_TITLE "debug.overlay.title"
#define DEBUG_LOCALE_KEY_FRAME_TIME "debug.overlay.frame_time"
#define DEBUG_LOCALE_KEY_DRAW_CALLS "debug.overlay.draw_calls"
#define DEBUG_LOCALE_KEY_ARENA_USAGE "debug.overlay.arena_usage"

#define DEBUG_PARAM_FRAME_MS "frame_ms"
#define DEBUG_PARAM_DRAW_CALLS "draw_calls"
#define DEBUG_PARAM_USED_KB "used_kb"
#define DEBUG_PARAM_CAP_KB "cap_kb"

#define PROFILER_OVERLAY_PANEL_W 320.0f
#define PROFILER_OVERLAY_PANEL_H 180.0f
#define PROFILER_OVERLAY_MARGIN 16.0f
#define PROFILER_OVERLAY_ROW_H 24.0f
#define PROFILER_OVERLAY_START_Y 20.0f
#define PROFILER_OVERLAY_STEP_Y 30.0f
#define PROFILER_OVERLAY_ROW_3 3.0f

#define PROFILER_OVERLAY_BG_COLOR_R 0.05f
#define PROFILER_OVERLAY_BG_COLOR_G 0.05f
#define PROFILER_OVERLAY_BG_COLOR_B 0.05f
#define PROFILER_OVERLAY_BG_COLOR_A 0.85f

#define PROFILER_OVERLAY_TEXT_COLOR_R 1.0f
#define PROFILER_OVERLAY_TEXT_COLOR_G 1.0f
#define PROFILER_OVERLAY_TEXT_COLOR_B 1.0f
#define PROFILER_OVERLAY_TEXT_COLOR_A 1.0f

#define PROFILER_OVERLAY_BYTES_PER_KB 1024U

#define REPLAY_MAGIC "REPLAY01"
#define REPLAY_MAGIC_LEN 8U
#define REPLAY_FORMAT_VERSION 1U
#define REPLAY_MAX_EVENTS_PER_TICK 16U
#define REPLAY_MAX_TICKS 4096U
#define REPLAY_GROWTH_FACTOR 2U
#define REPLAY_HASH_BASIS 14695981039346656037ULL
#define REPLAY_HASH_PRIME 1099511628211ULL

typedef enum TelemetryPhase {
    TELEMETRY_PHASE_INPUT = 0,
    TELEMETRY_PHASE_PHYSICS = 1,
    TELEMETRY_PHASE_GAMEPLAY = 2,
    TELEMETRY_PHASE_ANIMATION = 3,
    TELEMETRY_PHASE_RENDER_PREP = 4,
    TELEMETRY_PHASE_RENDER_GPU = 5,
    TELEMETRY_PHASE_UI = 6,
    TELEMETRY_PHASE_AUDIO = 7
} TelemetryPhase;

typedef struct FrameTelemetrySample {
    uint64_t frame_index;
    float total_frame_ms;
    float phase_ms[TELEMETRY_PHASE_COUNT];
    size_t permanent_arena_bytes;
    size_t scene_arena_bytes;
    size_t frame_arena_bytes;
    uint32_t active_entities;
    uint32_t draw_calls;
    uint32_t culled_items;
    uint32_t rendered_items;
    uint32_t physics_contacts;
    uint32_t missing_i18n_keys;
} FrameTelemetrySample;

typedef struct TelemetryStats {
    float avg_frame_ms;
    float min_frame_ms;
    float max_frame_ms;
    float avg_phase_ms[TELEMETRY_PHASE_COUNT];
    size_t peak_frame_arena_bytes;
    uint32_t avg_draw_calls;
    uint32_t max_draw_calls;
    uint32_t total_frames_recorded;
    bool frame_budget_exceeded;
    bool draw_budget_exceeded;
    bool arena_budget_exceeded;
} TelemetryStats;

typedef struct TelemetryBudgetConfig {
    float max_frame_ms;
    uint32_t max_draw_calls;
    size_t max_arena_bytes;
} TelemetryBudgetConfig;

#endif
