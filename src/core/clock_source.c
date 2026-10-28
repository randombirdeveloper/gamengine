#include "core/clock_source.h"
#include <string.h>
#include "core/clock_defs.h"
#include "core/core_defs.h"

EngineResult clock_source_init(
    ClockSource *source,
    const ClockSourceVTable *vtable,
    void *user_data)
{
    if (source == NULL || vtable == NULL ||
        vtable->now_ticks == NULL || vtable->frequency == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    source->vtable = *vtable;
    source->user_data = user_data;
    if (source->vtable.frequency(source->user_data) == CLOCK_FREQ_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

uint64_t clock_source_now_ticks(const ClockSource *source)
{
    if (source == NULL || source->vtable.now_ticks == NULL) {
        return CLOCK_TICKS_ZERO;
    }
    return source->vtable.now_ticks(source->user_data);
}

uint64_t clock_source_frequency(const ClockSource *source)
{
    if (source == NULL || source->vtable.frequency == NULL) {
        return CLOCK_FREQ_ZERO;
    }
    return source->vtable.frequency(source->user_data);
}

double clock_source_ticks_to_seconds(const ClockSource *source, uint64_t ticks)
{
    uint64_t freq = clock_source_frequency(source);
    if (freq == CLOCK_FREQ_ZERO) {
        return CLOCK_SECONDS_ZERO;
    }
    return (double)ticks / (double)freq;
}

double clock_source_elapsed_seconds(
    const ClockSource *source,
    uint64_t start_ticks,
    uint64_t end_ticks)
{
    if (end_ticks <= start_ticks) {
        return CLOCK_SECONDS_ZERO;
    }
    return clock_source_ticks_to_seconds(source, end_ticks - start_ticks);
}
