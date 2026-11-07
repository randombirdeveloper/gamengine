#ifndef GAME_FPS_SHOT_H
#define GAME_FPS_SHOT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_feedback_events.h"
#include "game/fps_hospital.h"
#include "game/fps_monster.h"
#include "game/fps_player.h"
#include "game/fps_surface_query.h"
#include "game/fps_weapon.h"
#include "math/quat.h"
#include "math/ray3.h"

typedef struct FpsGame FpsGame;

typedef struct FpsPelletHit {
    uint32_t pellet_index;
    Ray3 ray;
    FpsSurfaceHit surface_hit;
    int32_t monster_index;
    bool is_monster;
    bool is_backstab;
    bool is_headshot;
    uint32_t damage;
} FpsPelletHit;

typedef struct FpsDamageAccum {
    int32_t monster_index;
    uint32_t target_generation;
    uint32_t session_generation;
    uint32_t total_damage;
    bool is_backstab;
    bool is_headshot;
    uint32_t hit_count;
} FpsDamageAccum;

typedef struct FpsDamageAccumParam {
    int32_t monster_index;
    uint32_t target_generation;
    uint32_t session_generation;
    uint32_t damage;
    bool is_backstab;
    bool is_headshot;
} FpsDamageAccumParam;

typedef struct FpsAimResult {
    Vec3 point;
    float distance;
    int32_t monster_index;
    Ray3AabbContact contact;
    bool is_backstab;
} FpsAimResult;

typedef struct FpsPelletBasis {
    Vec3 muzzle_dir;
    Vec3 right;
    Vec3 up;
    float eff_spread_rad;
} FpsPelletBasis;

typedef struct FpsPelletTraceRequest {
    const struct FpsShotRequest *shot_request;
    const FpsWeaponProfile *profile;
    Ray3 ray;
    uint32_t pellet_index;
} FpsPelletTraceRequest;

typedef struct FpsShotRequest {
    const FpsPlayer *player;
    FpsWeaponInventory *weapons;
    const FpsHospital *hospital;
    const FpsMonster *monsters;
    uint32_t monster_count;
    uint64_t shot_id;
    float elapsed_seconds;
    uint32_t session_generation;
    uint64_t tick;
    Quat camera_orientation;
    const struct FpsRoomLightManager *room_lights;
} FpsShotRequest;

typedef struct FpsShotResult {
    uint64_t shot_id;
    uint32_t weapon;
    bool accepted;
    Vec3 muzzle_position;
    Vec3 aim_direction;
    float range;
    uint32_t audio_event;
    FpsPelletHit *pellet_hits;
    size_t pellet_capacity;
    size_t pellet_count;
    FpsDamageAccum *monster_damages;
    size_t damage_capacity;
    size_t damage_count;
} FpsShotResult;

ENGINE_NODISCARD EngineResult fps_shot_execute(
    const FpsShotRequest *request,
    FpsShotResult *out_result);

ENGINE_NODISCARD EngineResult fps_shot_apply_to_game(
    FpsGame *game,
    const FpsShotResult *shot_result,
    FpsFeedbackWriter *feedback);

#endif
