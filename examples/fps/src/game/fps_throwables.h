#ifndef GAME_FPS_THROWABLES_H
#define GAME_FPS_THROWABLES_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_build_wall.h"
#include "game/fps_hospital.h"
#include "game/fps_player.h"
#include "game/fps_throwable_tuning.h"
#include "game/fps_throwables_defs.h"
#include "game/fps_weapon.h"
#include "math/quat.h"

typedef struct FpsThrowable {
    Vec3 position;
    Vec3 velocity;
    Quat rotation;
    float fuse_remaining;
    uint32_t kind;
    uint32_t weapon_type;
    uint32_t current_mag;
    uint32_t reserve_ammo;
    uint32_t generation;
    bool is_active;
} FpsThrowable;

typedef struct FpsThrowableExplosion {
    Vec3 position;
    float radius;
    uint64_t source_id;
    uint32_t kind;
    uint32_t damage;
    uint32_t weapon_type;
    uint32_t current_mag;
    uint32_t reserve_ammo;
    uint32_t slot;
    uint32_t generation;
} FpsThrowableExplosion;

typedef struct FpsThrowableExplosionBatch {
    FpsThrowableExplosion entries[FPS_THROWABLE_EXPLOSION_CAPACITY];
    uint32_t count;
} FpsThrowableExplosionBatch;

typedef struct FpsSmokeCloud {
    Vec3 position;
    float radius;
    float remaining_seconds;
    float total_seconds;
    bool is_active;
} FpsSmokeCloud;

typedef struct FpsThrowableWorld {
    FpsThrowableTuning tuning;
    FpsThrowable items[FPS_THROWABLE_CAPACITY];
    FpsSmokeCloud clouds[FPS_THROWABLE_SMOKE_CLOUD_CAPACITY];
    uint32_t inventory[FPS_THROWABLE_TOTAL_KIND_COUNT];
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

ENGINE_NODISCARD EngineResult fps_throwables_throw_weapon(
    FpsThrowableWorld *world,
    const FpsPlayer *player,
    FpsWeaponInventory *weapons,
    bool *out_thrown);

ENGINE_NODISCARD EngineResult fps_throwables_step(
    FpsThrowableWorld *world,
    const FpsHospital *hospital,
    float delta_time,
    FpsThrowableExplosionBatch *out_explosions);

ENGINE_NODISCARD EngineResult fps_throwables_step_walls(
    FpsThrowableWorld *world,
    const FpsHospital *hospital,
    const FpsBuildWallManager *build_walls,
    float delta_time,
    FpsThrowableExplosionBatch *out_explosions);

ENGINE_NODISCARD EngineResult fps_throwables_acknowledge(
    FpsThrowableWorld *world,
    const FpsThrowableExplosion *explosion);

ENGINE_NODISCARD EngineResult fps_throwables_spawn_smoke(
    FpsThrowableWorld *world,
    Vec3 position,
    float radius,
    float duration_seconds);

ENGINE_NODISCARD bool fps_throwables_is_point_in_smoke(
    const FpsThrowableWorld *world,
    Vec3 point);

ENGINE_NODISCARD bool fps_throwables_is_line_in_smoke(
    const FpsThrowableWorld *world,
    Vec3 start,
    Vec3 end);

#endif
