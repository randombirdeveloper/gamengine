#ifndef GAME_DUNGEON_PARTICLES_H
#define GAME_DUNGEON_PARTICLES_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_particles_defs.h"

typedef struct DungeonParticle {
    float x;
    float y;
    float vx;
    float vy;
    float life;
    float max_life;
    uint32_t color;
    bool is_alive;
} DungeonParticle;

typedef struct DungeonParticlePool {
    DungeonParticle particles[DUNGEON_MAX_PARTICLES];
    uint32_t next_index;
} DungeonParticlePool;

ENGINE_NODISCARD EngineResult dungeon_particles_init(
    DungeonParticlePool *pool);

ENGINE_NODISCARD EngineResult dungeon_particles_emit_burst(
    DungeonParticlePool *pool,
    float center_x,
    float center_y,
    uint32_t count,
    uint32_t color,
    float speed,
    float lifetime);

ENGINE_NODISCARD EngineResult dungeon_particles_update(
    DungeonParticlePool *pool,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_particles_render(
    const DungeonParticlePool *pool,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float cam_x,
    float cam_y);

ENGINE_NODISCARD uint32_t dungeon_particles_get_alive_count(
    const DungeonParticlePool *pool);

#endif
