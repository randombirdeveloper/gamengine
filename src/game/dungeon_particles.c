#include "game/dungeon_particles.h"
#include <math.h>
#include "game/dungeon_defs.h"

EngineResult dungeon_particles_init(DungeonParticlePool *pool)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PARTICLES; ++i) {
        pool->particles[i].x = DUNGEON_F32_ZERO;
        pool->particles[i].y = DUNGEON_F32_ZERO;
        pool->particles[i].vx = DUNGEON_F32_ZERO;
        pool->particles[i].vy = DUNGEON_F32_ZERO;
        pool->particles[i].life = DUNGEON_F32_ZERO;
        pool->particles[i].max_life = DUNGEON_F32_ZERO;
        pool->particles[i].color = DUNGEON_U32_ZERO;
        pool->particles[i].is_alive = false;
    }
    pool->next_index = DUNGEON_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_particles_emit_burst(
    DungeonParticlePool *pool,
    float center_x,
    float center_y,
    uint32_t count,
    uint32_t color,
    float speed,
    float lifetime)
{
    if (pool == NULL || count == DUNGEON_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float use_speed = (speed <= DUNGEON_F32_ZERO) ? DUNGEON_PARTICLE_SPEED_DEFAULT : speed;
    float use_life = (lifetime <= DUNGEON_F32_ZERO) ? DUNGEON_PARTICLE_LIFETIME_DEFAULT : lifetime;

    for (uint32_t i = DUNGEON_U32_ZERO; i < count; ++i) {
        uint32_t slot = pool->next_index;
        pool->next_index = (pool->next_index + DUNGEON_U32_ONE) % DUNGEON_MAX_PARTICLES;

        float angle = ((float)i / (float)count) * DUNGEON_PARTICLE_PI_TWO;
        pool->particles[slot].x = center_x;
        pool->particles[slot].y = center_y;
        pool->particles[slot].vx = cosf(angle) * use_speed;
        pool->particles[slot].vy = sinf(angle) * use_speed;
        pool->particles[slot].life = use_life;
        pool->particles[slot].max_life = use_life;
        pool->particles[slot].color = color;
        pool->particles[slot].is_alive = true;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_particles_update(DungeonParticlePool *pool, float delta_seconds)
{
    if (pool == NULL || delta_seconds < DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PARTICLES; ++i) {
        if (!pool->particles[i].is_alive) {
            continue;
        }
        pool->particles[i].life -= delta_seconds;
        if (pool->particles[i].life <= DUNGEON_F32_ZERO) {
            pool->particles[i].is_alive = false;
            continue;
        }
        pool->particles[i].x += pool->particles[i].vx * delta_seconds;
        pool->particles[i].y += pool->particles[i].vy * delta_seconds;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_particles_render(
    const DungeonParticlePool *pool,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float cam_x,
    float cam_y)
{
    if (pool == NULL || pixels == NULL || width == DUNGEON_U32_ZERO || height == DUNGEON_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PARTICLES; ++i) {
        if (!pool->particles[i].is_alive) {
            continue;
        }
        int32_t sx = (int32_t)(pool->particles[i].x - cam_x);
        int32_t sy = (int32_t)(pool->particles[i].y - cam_y);
        for (int32_t dy = DUNGEON_I32_ZERO; dy < DUNGEON_PARTICLE_SIZE_DEFAULT; ++dy) {
            int32_t py = sy + dy;
            if (py < DUNGEON_I32_ZERO || py >= (int32_t)height) {
                continue;
            }
            size_t row_offset = (size_t)py * (size_t)width;
            for (int32_t dx = DUNGEON_I32_ZERO; dx < DUNGEON_PARTICLE_SIZE_DEFAULT; ++dx) {
                int32_t px = sx + dx;
                if (px < DUNGEON_I32_ZERO || px >= (int32_t)width) {
                    continue;
                }
                pixels[row_offset + (size_t)px] = pool->particles[i].color;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_particles_get_alive_count(const DungeonParticlePool *pool)
{
    if (pool == NULL) {
        return DUNGEON_U32_ZERO;
    }
    uint32_t count = DUNGEON_U32_ZERO;
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_PARTICLES; ++i) {
        if (pool->particles[i].is_alive) {
            count += DUNGEON_U32_ONE;
        }
    }
    return count;
}
