#ifndef GAME_FPS_GAME_AIM_H
#define GAME_FPS_GAME_AIM_H
#include "game/fps_game.h"
ENGINE_NODISCARD EngineResult fps_game_aim_step(
    FpsGame *game, const FpsGameInput *input, float delta_time, bool hand_busy, FpsFeedbackWriter *feedback);
#endif
