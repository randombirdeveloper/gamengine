#ifndef GAME_FPS_MONSTER_WORLD_H
#define GAME_FPS_MONSTER_WORLD_H
#include "game/fps_hospital.h"
#include "game/fps_monster.h"
#include "game/fps_player.h"
ENGINE_NODISCARD EngineResult fps_monster_step_world(FpsMonster *monster, const FpsHospital *hospital,
    const FpsPlayer *player, float delta_time, uint32_t *out_audio, uint32_t *out_damage);
#endif
