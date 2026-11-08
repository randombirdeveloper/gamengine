#ifndef GAME_FPS_INTERACTION_TUNING_H
#define GAME_FPS_INTERACTION_TUNING_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_energy.h"
#include "game/fps_gurney_mobility.h"
#include "game/fps_throwables.h"
#include "game/fps_viewmodel_anim.h"
#include "game/fps_weapon_pickups.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct FpsMagazineTuning {
    float lifetime_seconds;
    float gravity;
    float drag;
    float bounce;
    float floor_y;
    float ray_origin_offset_y;
    float ray_max_distance;
} FpsMagazineTuning;

typedef struct FpsHandTuning {
    float reach_seconds;
    float grasp_seconds;
    float move_leaf_seconds;
    float locked_jiggle_seconds;
    float release_seconds;
} FpsHandTuning;

typedef struct FpsGurneyTuning {
    float approach_seconds;
    float lowering_seconds;
    float rising_seconds;
} FpsGurneyTuning;

typedef struct FpsTacticalTuning {
    float shot_interval_seconds;
    float hearing_radius;
    float clear_sound_ratio;
    float uncertainty_radius;
    float search_seconds;
    float placement_distance;
    float fragment_seconds;
    float fragment_speed;
    float crack_gap;
    uint32_t required_shots;
} FpsTacticalTuning;

typedef struct FpsInteractionTuning {
    FpsTacticalTuning tactical;
    FpsMagazineTuning magazine;
    FpsHandTuning hand;
    FpsGurneyTuning gurney;
    FpsGurneyMobilityTuning gurney_mobility;
    FpsEnergyTuning energy;
    FpsThrowableTuning throwable;
    FpsWeaponPickupTuning pickup;
    FpsWeaponTrickTuning weapon_trick;
} FpsInteractionTuning;

ENGINE_NODISCARD EngineResult fps_interaction_tuning_load(
    Allocator *allocator,
    VfsContext *vfs,
    FpsInteractionTuning *out_tuning);

ENGINE_NODISCARD EngineResult fps_interaction_tuning_validate(
    const FpsInteractionTuning *tuning);

#endif
