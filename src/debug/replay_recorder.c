#include "debug/replay_recorder.h"
#include <string.h>

ENGINE_NODISCARD EngineResult replay_recorder_init(
    ReplayRecorder *rec,
    Allocator *allocator,
    uint64_t initial_seed,
    uint32_t initial_capacity)
{
    if (rec == NULL || allocator == NULL || initial_capacity == TELEMETRY_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(rec, (int)TELEMETRY_U32_ZERO, sizeof(ReplayRecorder));
    rec->allocator = allocator;
    rec->initial_seed = initial_seed;
    rec->tick_capacity = initial_capacity;
    rec->tick_count = TELEMETRY_U32_ZERO;

    size_t alloc_bytes = (size_t)initial_capacity * sizeof(ReplayTickEntry);
    return allocator_alloc(allocator, alloc_bytes, _Alignof(ReplayTickEntry), (void **)&rec->ticks);
}

ENGINE_NODISCARD EngineResult replay_recorder_cleanup(
    ReplayRecorder *rec)
{
    if (rec == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (rec->ticks != NULL && rec->allocator != NULL) {
        size_t alloc_bytes = (size_t)rec->tick_capacity * sizeof(ReplayTickEntry);
        engine_result_ignore(allocator_free(rec->allocator, rec->ticks, alloc_bytes));
    }
    rec->ticks = NULL;
    rec->tick_count = TELEMETRY_U32_ZERO;
    rec->tick_capacity = TELEMETRY_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult replay_recorder_record_tick(
    ReplayRecorder *rec,
    uint64_t tick,
    const PlatformEvent *events,
    uint32_t count)
{
    if (rec == NULL || (count > TELEMETRY_U32_ZERO && events == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (count > REPLAY_MAX_EVENTS_PER_TICK) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    if (rec->tick_count >= rec->tick_capacity) {
        uint32_t new_cap = rec->tick_capacity * REPLAY_GROWTH_FACTOR;
        if (new_cap > REPLAY_MAX_TICKS) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
        size_t old_bytes = (size_t)rec->tick_capacity * sizeof(ReplayTickEntry);
        size_t new_bytes = (size_t)new_cap * sizeof(ReplayTickEntry);
        ReplayTickEntry *new_ticks = NULL;
        EngineResult res = allocator_alloc(rec->allocator, new_bytes, _Alignof(ReplayTickEntry), (void **)&new_ticks);
        if (res != ENGINE_RESULT_OK) return res;
        memcpy(new_ticks, rec->ticks, old_bytes);
        engine_result_ignore(allocator_free(rec->allocator, rec->ticks, old_bytes));
        rec->ticks = new_ticks;
        rec->tick_capacity = new_cap;
    }

    ReplayTickEntry *entry = &rec->ticks[rec->tick_count++];
    entry->tick_index = tick;
    entry->event_count = count;
    for (uint32_t i = TELEMETRY_U32_ZERO; i < count; ++i) {
        entry->events[i] = events[i];
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult replay_recorder_serialize(
    const ReplayRecorder *rec,
    Allocator *out_allocator,
    void **out_buffer,
    size_t *out_size)
{
    if (rec == NULL || out_allocator == NULL || out_buffer == NULL || out_size == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    size_t header_size = sizeof(ReplayHeader);
    size_t ticks_size = (size_t)rec->tick_count * sizeof(ReplayTickEntry);
    size_t total_size = header_size + ticks_size;

    void *buf = NULL;
    EngineResult res = allocator_alloc(out_allocator, total_size, _Alignof(ReplayHeader), &buf);
    if (res != ENGINE_RESULT_OK) return res;

    ReplayHeader *hdr = (ReplayHeader *)buf;
    memcpy(hdr->magic, REPLAY_MAGIC, REPLAY_MAGIC_LEN);
    hdr->version = REPLAY_FORMAT_VERSION;
    hdr->tick_count = rec->tick_count;
    hdr->initial_seed = rec->initial_seed;

    if (ticks_size > TELEMETRY_U32_ZERO) {
        uint8_t *payload = (uint8_t *)buf + header_size;
        memcpy(payload, rec->ticks, ticks_size);
    }

    *out_buffer = buf;
    *out_size = total_size;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD uint64_t replay_compute_state_hash(
    uint64_t prev_hash,
    const void *data,
    size_t byte_count)
{
    if (data == NULL || byte_count == TELEMETRY_U32_ZERO) {
        return prev_hash;
    }
    uint64_t hash = (prev_hash == TELEMETRY_U32_ZERO) ? REPLAY_HASH_BASIS : prev_hash;
    const uint8_t *bytes = (const uint8_t *)data;

    for (size_t i = TELEMETRY_U32_ZERO; i < byte_count; ++i) {
        hash ^= (uint64_t)bytes[i];
        hash *= REPLAY_HASH_PRIME;
    }
    return hash;
}
