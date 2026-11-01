#ifndef CORE_ENGINE_APP_PACER_H
#define CORE_ENGINE_APP_PACER_H

#include <stdbool.h>
#include <stdint.h>
#include "core/clock_source.h"
#include "core/compiler_attributes.h"
#include "core/engine_app_pacer_defs.h"
#include "core/engine_result.h"
#include "platform/platform_window.h"

typedef struct EngineAppPacerConfig {
    uint32_t frame_limit_hz;
    bool vsync_enabled;
    bool presentation_handles_pacing;
    bool is_headless;
    size_t headless_frame_limit;
} EngineAppPacerConfig;

typedef struct EngineAppPacer {
    ClockSource clock;
    EngineAppPacerConfig config;
    size_t headless_frames_run;
    uint64_t prev_ticks;
    uint64_t curr_ticks;
    uint64_t next_frame_target_ticks;
} EngineAppPacer;

ENGINE_NODISCARD EngineResult engine_app_pacer_init(
    EngineAppPacer *pacer,
    const ClockSource *clock,
    const EngineAppPacerConfig *config);

ENGINE_NODISCARD double engine_app_pacer_begin_frame(
    EngineAppPacer *pacer);

void engine_app_pacer_end_frame(
    EngineAppPacer *pacer,
    PlatformWindow *window);

ENGINE_NODISCARD bool engine_app_pacer_is_running(
    const EngineAppPacer *pacer);

void engine_app_pacer_reset_reference(
    EngineAppPacer *pacer);

#endif
