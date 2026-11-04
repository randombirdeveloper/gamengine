#ifndef GAME_FPS_MONSTER_SPAWN_H
#define GAME_FPS_MONSTER_SPAWN_H
#include "game/fps_game.h"
typedef struct FpsMonsterSpawnRequest {
    uint32_t kind;
    Vec3 position;
    float patrol_radius;
} FpsMonsterSpawnRequest;
ENGINE_NODISCARD EngineResult fps_monster_spawn(FpsGame *game, FpsMonster *out_monster, const FpsMonsterSpawnRequest *request);
#endif
