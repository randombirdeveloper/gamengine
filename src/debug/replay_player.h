#ifndef DEBUG_REPLAY_PLAYER_H
#define DEBUG_REPLAY_PLAYER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "debug/debug_defs.h"
#include "debug/replay_recorder.h"
#include "memory/allocator.h"
#include "platform/platform_events.h"

typedef struct ReplayPlayer {
    Allocator *allocator;
    uint64_t initial_seed;
    ReplayTickEntry *ticks;
    uint32_t tick_count;
    uint32_t current_cursor;
    bool is_loaded;
} ReplayPlayer;

ENGINE_NODISCARD EngineResult replay_player_init(
    ReplayPlayer *player,
    Allocator *allocator);

ENGINE_NODISCARD EngineResult replay_player_cleanup(
    ReplayPlayer *player);

ENGINE_NODISCARD EngineResult replay_player_load(
    ReplayPlayer *player,
    const void *buffer,
    size_t size);

ENGINE_NODISCARD uint64_t replay_player_get_initial_seed(
    const ReplayPlayer *player);

ENGINE_NODISCARD EngineResult replay_player_poll_tick(
    ReplayPlayer *player,
    uint64_t tick,
    const PlatformEvent **out_events,
    uint32_t *out_count);

ENGINE_NODISCARD bool replay_player_is_finished(
    const ReplayPlayer *player);

ENGINE_NODISCARD uint32_t replay_player_get_tick_count(
    const ReplayPlayer *player);

#endif
