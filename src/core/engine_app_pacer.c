#include "core/engine_app_pacer.h"
#include "core/clock_defs.h"
#include "core/core_defs.h"

EngineResult engine_app_pacer_init(
    EngineAppPacer *pacer,
    const ClockSource *clock,
    const EngineAppPacerConfig *config)
{
    if (pacer == NULL || clock == NULL || config == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    pacer->clock = *clock;
    pacer->config = *config;
    pacer->headless_frames_run = SIZE_ZERO;
    pacer->prev_ticks = clock_source_now_ticks(&pacer->clock);
    pacer->curr_ticks = pacer->prev_ticks;
    pacer->next_frame_target_ticks = pacer->prev_ticks;
    return ENGINE_RESULT_OK;
}

double engine_app_pacer_begin_frame(EngineAppPacer *pacer)
{
    if (pacer == NULL) {
        return ENGINE_APP_PACER_DELTA_ZERO;
    }
    pacer->curr_ticks = clock_source_now_ticks(&pacer->clock);
    double delta = clock_source_elapsed_seconds(&pacer->clock, pacer->prev_ticks, pacer->curr_ticks);
    pacer->prev_ticks = pacer->curr_ticks;
    if (pacer->next_frame_target_ticks == ENGINE_APP_PACER_TICKS_ZERO) {
        pacer->next_frame_target_ticks = pacer->curr_ticks;
    }
    return delta;
}

void engine_app_pacer_end_frame(
    EngineAppPacer *pacer,
    PlatformWindow *window)
{
    if (pacer == NULL) {
        return;
    }
    if (pacer->config.is_headless) {
        pacer->headless_frames_run += SIZE_ONE;
        return;
    }
    if (pacer->config.vsync_enabled || pacer->config.presentation_handles_pacing) {
        return;
    }
    if (pacer->config.frame_limit_hz == ENGINE_APP_PACER_HZ_UNLIMITED) {
        return;
    }
    uint64_t freq = clock_source_frequency(&pacer->clock);
    if (freq == ENGINE_APP_PACER_TICKS_ZERO) {
        return;
    }
    uint64_t interval = freq / (uint64_t)pacer->config.frame_limit_hz;
    pacer->next_frame_target_ticks += interval;
    uint64_t now = clock_source_now_ticks(&pacer->clock);
    uint64_t drift_limit = interval * ENGINE_APP_PACER_DRIFT_THRESHOLD_FACTOR;
    if (now > pacer->next_frame_target_ticks + drift_limit) {
        pacer->next_frame_target_ticks = now + interval;
        return;
    }
    if (now < pacer->next_frame_target_ticks) {
        uint64_t remaining_ticks = pacer->next_frame_target_ticks - now;
        double remaining_sec = clock_source_ticks_to_seconds(&pacer->clock, remaining_ticks);
        uint32_t delay_ms = (uint32_t)(remaining_sec * ENGINE_APP_PACER_MS_PER_SECOND);
        if (delay_ms >= ENGINE_APP_PACER_MIN_DELAY_MS && window != NULL) {
            platform_window_delay_ms(window, delay_ms);
        }
    }
}

bool engine_app_pacer_is_running(const EngineAppPacer *pacer)
{
    if (pacer == NULL) {
        return false;
    }
    if (pacer->config.is_headless && pacer->headless_frames_run >= pacer->config.headless_frame_limit) {
        return false;
    }
    return true;
}

void engine_app_pacer_reset_reference(EngineAppPacer *pacer)
{
    if (pacer == NULL) {
        return;
    }
    uint64_t now = clock_source_now_ticks(&pacer->clock);
    pacer->prev_ticks = now;
    pacer->curr_ticks = now;
    pacer->next_frame_target_ticks = now;
}
