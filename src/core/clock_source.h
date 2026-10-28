#ifndef CORE_CLOCK_SOURCE_H
#define CORE_CLOCK_SOURCE_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct ClockSourceVTable {
    uint64_t (*now_ticks)(void *user_data);
    uint64_t (*frequency)(void *user_data);
} ClockSourceVTable;

typedef struct ClockSource {
    ClockSourceVTable vtable;
    void *user_data;
} ClockSource;

ENGINE_NODISCARD EngineResult clock_source_init(
    ClockSource *source,
    const ClockSourceVTable *vtable,
    void *user_data);

uint64_t clock_source_now_ticks(const ClockSource *source);

uint64_t clock_source_frequency(const ClockSource *source);

double clock_source_ticks_to_seconds(const ClockSource *source, uint64_t ticks);

double clock_source_elapsed_seconds(
    const ClockSource *source,
    uint64_t start_ticks,
    uint64_t end_ticks);

#endif
