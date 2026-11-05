#ifndef GAME_FPS_MONSTER_SIMULATION_H
#define GAME_FPS_MONSTER_SIMULATION_H
#include "game/fps_game.h"
ENGINE_NODISCARD EngineResult fps_monster_simulation_step(FpsGame *game, float delta_time, FpsFeedbackWriter *feedback);
ENGINE_NODISCARD EngineResult fps_monster_simulation_finish_deaths(FpsGame *game, float delta_time);
#endif
