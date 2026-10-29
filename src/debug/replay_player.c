#include "debug/replay_player.h"
#include <string.h>

ENGINE_NODISCARD EngineResult replay_player_init(
    ReplayPlayer *player,
    Allocator *allocator)
{
    if (player == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(player, (int)TELEMETRY_U32_ZERO, sizeof(ReplayPlayer));
    player->allocator = allocator;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult replay_player_cleanup(
    ReplayPlayer *player)
{
    if (player == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (player->ticks != NULL && player->allocator != NULL) {
        size_t alloc_bytes = (size_t)player->tick_count * sizeof(ReplayTickEntry);
        engine_result_ignore(allocator_free(player->allocator, player->ticks, alloc_bytes));
    }
    player->ticks = NULL;
    player->tick_count = TELEMETRY_U32_ZERO;
    player->current_cursor = TELEMETRY_U32_ZERO;
    player->is_loaded = false;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult replay_player_load(
    ReplayPlayer *player,
    const void *buffer,
    size_t size)
{
    if (player == NULL || buffer == NULL || size < sizeof(ReplayHeader)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    const ReplayHeader *hdr = (const ReplayHeader *)buffer;
    if (memcmp(hdr->magic, REPLAY_MAGIC, REPLAY_MAGIC_LEN) != TELEMETRY_U32_ZERO) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    if (hdr->version != REPLAY_FORMAT_VERSION) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }

    size_t expected_size = sizeof(ReplayHeader) + ((size_t)hdr->tick_count * sizeof(ReplayTickEntry));
    if (size != expected_size) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }

    engine_result_ignore(replay_player_cleanup(player));

    player->initial_seed = hdr->initial_seed;
    player->tick_count = hdr->tick_count;
    player->current_cursor = TELEMETRY_U32_ZERO;

    if (hdr->tick_count > TELEMETRY_U32_ZERO) {
        size_t ticks_bytes = (size_t)hdr->tick_count * sizeof(ReplayTickEntry);
        EngineResult res = allocator_alloc(player->allocator, ticks_bytes, _Alignof(ReplayTickEntry), (void **)&player->ticks);
        if (res != ENGINE_RESULT_OK) return res;

        const uint8_t *payload = (const uint8_t *)buffer + sizeof(ReplayHeader);
        memcpy(player->ticks, payload, ticks_bytes);
    }

    player->is_loaded = true;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD uint64_t replay_player_get_initial_seed(
    const ReplayPlayer *player)
{
    return (player != NULL) ? player->initial_seed : (uint64_t)TELEMETRY_U32_ZERO;
}

ENGINE_NODISCARD EngineResult replay_player_poll_tick(
    ReplayPlayer *player,
    uint64_t tick,
    const PlatformEvent **out_events,
    uint32_t *out_count)
{
    if (player == NULL || out_events == NULL || out_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_events = NULL;
    *out_count = TELEMETRY_U32_ZERO;

    if (!player->is_loaded || player->current_cursor >= player->tick_count) {
        return ENGINE_RESULT_OK;
    }

    const ReplayTickEntry *entry = &player->ticks[player->current_cursor];
    if (entry->tick_index == tick) {
        *out_events = entry->events;
        *out_count = entry->event_count;
        player->current_cursor++;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD bool replay_player_is_finished(
    const ReplayPlayer *player)
{
    return (player == NULL) || !player->is_loaded || (player->current_cursor >= player->tick_count);
}

ENGINE_NODISCARD uint32_t replay_player_get_tick_count(
    const ReplayPlayer *player)
{
    return (player != NULL) ? player->tick_count : TELEMETRY_U32_ZERO;
}
