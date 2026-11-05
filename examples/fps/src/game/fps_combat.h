#ifndef GAME_FPS_COMBAT_H
#define GAME_FPS_COMBAT_H

#include "game/fps_game.h"

typedef struct FpsCombatHit {
    int32_t monster_index;
    float distance;
    Vec3 position;
    bool is_backstab;
    bool blocked_by_world;
} FpsCombatHit;

typedef struct FpsDamageRequest {
    uint64_t source_id;
    uint32_t weapon;
    uint32_t monster_index;
    uint32_t target_generation;
    uint32_t session_generation;
    uint32_t damage;
    bool is_backstab;
    bool is_headshot;
    Vec3 hit_position;
    Vec3 hit_normal;
} FpsDamageRequest;

ENGINE_NODISCARD EngineResult fps_combat_trace(const FpsGame *game, FpsCombatHit *out_hit);

ENGINE_NODISCARD EngineResult fps_combat_apply_damage(
    FpsGame *game,
    const FpsDamageRequest *request,
    FpsFeedbackWriter *feedback);

AABB3 fps_combat_monster_bounds(const FpsMonster *monster);
bool fps_combat_monster_back_exposed(const FpsMonster *monster, Vec3 player_position);

#endif
