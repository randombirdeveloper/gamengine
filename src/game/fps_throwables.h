#ifndef GAME_FPS_THROWABLES_H
#define GAME_FPS_THROWABLES_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hospital.h"
#include "game/fps_player.h"
#include "game/fps_throwables_defs.h"
#include "math/quat.h"

typedef struct FpsThrowableTuning {
    float gravity;
    float drag;
    float bounce;
    float floor_y;
    float throw_speed;
    float upward_speed;
    float fuse_seconds;
    float grenade_radius;
    float flash_radius;
    float flash_seconds;
    float model_scale;
    uint32_t grenade_damage;
    uint32_t initial_grenades;
    uint32_t initial_flashes;
} FpsThrowableTuning;

typedef struct FpsThrowable {
    Vec3 position;
    Vec3 velocity;
    Quat rotation;
    float fuse_remaining;
    uint32_t kind;
    uint32_t generation;
    bool is_active;
} FpsThrowable;

typedef struct FpsThrowableExplosion {
    Vec3 position;
    float radius;
    uint64_t source_id;
    uint32_t kind;
    uint32_t damage;
} FpsThrowableExplosion;

typedef struct FpsThrowableExplosionBatch {
    FpsThrowableExplosion entries[FPS_THROWABLE_EXPLOSION_CAPACITY];
    uint32_t count;
} FpsThrowableExplosionBatch;

typedef struct FpsThrowableWorld {
    FpsThrowableTuning tuning;
    FpsThrowable items[FPS_THROWABLE_CAPACITY];
    uint32_t inventory[FPS_THROWABLE_KIND_COUNT];
    uint32_t next_generation;
    float flash_alpha;
} FpsThrowableWorld;

ENGINE_NODISCARD EngineResult fps_throwables_init(
    FpsThrowableWorld *world,
    const FpsThrowableTuning *tuning);

ENGINE_NODISCARD EngineResult fps_throwables_throw(
    FpsThrowableWorld *world,
    const FpsPlayer *player,
    uint32_t kind,
    bool *out_thrown);

ENGINE_NODISCARD EngineResult fps_throwables_step(
    FpsThrowableWorld *world,
    const FpsHospital *hospital,
    float delta_time,
    FpsThrowableExplosionBatch *out_explosions);

#endif
