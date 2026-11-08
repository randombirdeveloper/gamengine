#ifndef GAME_FPS_GAME_PLAYER_H
#define GAME_FPS_GAME_PLAYER_H
#include "game/fps_game.h"
ENGINE_NODISCARD EngineResult fps_game_player_step(FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback);
ENGINE_NODISCARD EngineResult fps_game_player_step_energy_actions(FpsGame *game, FpsGameInput *input, float delta_time);
#endif
