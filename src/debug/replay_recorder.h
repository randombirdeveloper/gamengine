#ifndef DEBUG_REPLAY_RECORDER_H
#define DEBUG_REPLAY_RECORDER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "debug/debug_defs.h"
#include "memory/allocator.h"
#include "platform/platform_events.h"

typedef struct ReplayTickEntry {
    uint64_t tick_index;
    uint32_t event_count;
    PlatformEvent events[REPLAY_MAX_EVENTS_PER_TICK];
} ReplayTickEntry;

typedef struct ReplayHeader {
    char magic[REPLAY_MAGIC_LEN];
    uint32_t version;
    uint32_t tick_count;
    uint64_t initial_seed;
} ReplayHeader;

typedef struct ReplayRecorder {
    Allocator *allocator;
    uint64_t initial_seed;
    ReplayTickEntry *ticks;
    uint32_t tick_capacity;
    uint32_t tick_count;
} ReplayRecorder;

ENGINE_NODISCARD EngineResult replay_recorder_init(
    ReplayRecorder *rec,
    Allocator *allocator,
    uint64_t initial_seed,
    uint32_t initial_capacity);

ENGINE_NODISCARD EngineResult replay_recorder_cleanup(
    ReplayRecorder *rec);

ENGINE_NODISCARD EngineResult replay_recorder_record_tick(
    ReplayRecorder *rec,
    uint64_t tick,
    const PlatformEvent *events,
    uint32_t count);

ENGINE_NODISCARD EngineResult replay_recorder_serialize(
    const ReplayRecorder *rec,
    Allocator *out_allocator,
    void **out_buffer,
    size_t *out_size);

ENGINE_NODISCARD uint64_t replay_compute_state_hash(
    uint64_t prev_hash,
    const void *data,
    size_t byte_count);

#endif
