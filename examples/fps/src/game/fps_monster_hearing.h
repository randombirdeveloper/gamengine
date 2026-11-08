#ifndef GAME_FPS_MONSTER_HEARING_H
#define GAME_FPS_MONSTER_HEARING_H
#include "game/fps_game.h"
ENGINE_NODISCARD EngineResult fps_monster_hearing_listen(FpsGame *game, FpsMonster *monster, float delta_time);
ENGINE_NODISCARD EngineResult fps_monster_hearing_move(FpsMonster *monster, const FpsHospital *hospital, float delta_time);
#endif
