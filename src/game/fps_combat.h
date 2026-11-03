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

ENGINE_NODISCARD EngineResult fps_combat_trace(const FpsGame *game, FpsCombatHit *out_hit);

AABB3 fps_combat_monster_bounds(const FpsMonster *monster);
bool fps_combat_monster_back_exposed(const FpsMonster *monster, Vec3 player_position);

#endif
