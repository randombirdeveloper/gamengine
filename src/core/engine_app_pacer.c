#include "core/engine_app_pacer.h"
#include <time.h>
#include "core/clock_defs.h"
#include "core/core_defs.h"

static uint64_t pacer_clock_now_ticks(void *user_data)
{
    struct timespec ts = {0};
    (void)user_data;
    if (timespec_get(&ts, TIME_UTC) == ENGINE_APP_PACER_TIME_FAILURE) {
        return CLOCK_TICKS_ZERO;
    }
    return ((uint64_t)ts.tv_sec * ENGINE_APP_PACER_NSEC_PER_SEC) + (uint64_t)ts.tv_nsec;
}

static uint64_t pacer_clock_frequency(void *user_data)
{
    (void)user_data;
    return ENGINE_APP_PACER_NSEC_PER_SEC;
}

EngineResult engine_app_pacer_init(
    EngineAppPacer *pacer,
    bool is_headless,
    size_t headless_frame_limit)
{
    if (pacer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ClockSourceVTable vt = {pacer_clock_now_ticks, pacer_clock_frequency};
    EngineResult status = clock_source_init(&pacer->clock, &vt, NULL);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    pacer->is_headless = is_headless;
    pacer->headless_frame_limit = headless_frame_limit;
    pacer->headless_frames_run = SIZE_ZERO;
    pacer->prev_ticks = clock_source_now_ticks(&pacer->clock);
    pacer->curr_ticks = pacer->prev_ticks;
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
    return delta;
}

void engine_app_pacer_end_frame(
    EngineAppPacer *pacer,
    PlatformWindow *window)
{
    if (pacer == NULL) {
        return;
    }
    if (pacer->is_headless) {
        pacer->headless_frames_run += SIZE_ONE;
        return;
    }
    double elapsed = clock_source_elapsed_seconds(&pacer->clock, pacer->curr_ticks, clock_source_now_ticks(&pacer->clock));
    if (elapsed < ENGINE_APP_PACER_FIXED_DT && window != NULL) {
        uint32_t ms = (uint32_t)((ENGINE_APP_PACER_FIXED_DT - elapsed) * ENGINE_APP_PACER_MS_PER_SECOND);
        if (ms >= ENGINE_APP_PACER_MIN_DELAY_MS) {
            platform_window_delay_ms(window, ms);
        }
    }
}

bool engine_app_pacer_is_running(const EngineAppPacer *pacer)
{
    if (pacer == NULL) {
        return false;
    }
    if (pacer->is_headless && pacer->headless_frames_run >= pacer->headless_frame_limit) {
        return false;
    }
    return true;
}
