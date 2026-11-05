#ifndef GAME_FPS_MAGAZINE_PROPS_H
#define GAME_FPS_MAGAZINE_PROPS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hospital.h"
#include "game/fps_interaction_tuning.h"
#include "game/fps_magazine_props_defs.h"
#include "math/quat.h"
#include "math/vec3.h"

typedef struct FpsDroppedMagazine {
    uint32_t weapon_type;
    Vec3 position;
    Vec3 velocity;
    Quat rotation;
    float lifetime;
    bool is_active;
} FpsDroppedMagazine;

typedef struct FpsMagazinePool {
    FpsDroppedMagazine magazines[FPS_MAGAZINE_POOL_CAPACITY];
    FpsMagazineTuning tuning;
    uint32_t count;
    uint32_t next_index;
} FpsMagazinePool;

ENGINE_NODISCARD EngineResult fps_magazine_pool_init(
    FpsMagazinePool *pool);

ENGINE_NODISCARD EngineResult fps_magazine_pool_init_with_tuning(
    FpsMagazinePool *pool,
    const FpsMagazineTuning *tuning);

ENGINE_NODISCARD EngineResult fps_magazine_pool_spawn(
    FpsMagazinePool *pool,
    uint32_t weapon_type,
    Vec3 spawn_pos,
    Vec3 linear_vel);

ENGINE_NODISCARD EngineResult fps_magazine_pool_update(
    FpsMagazinePool *pool,
    float delta_time,
    const FpsHospital *hospital);

ENGINE_NODISCARD EngineResult fps_magazine_pool_clear(
    FpsMagazinePool *pool);

#endif
