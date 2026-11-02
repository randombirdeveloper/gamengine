#ifndef GAME_FPS_GAME_INTERPOLATION_H
#define GAME_FPS_GAME_INTERPOLATION_H
#include "game/fps_game_module.h"
ENGINE_NODISCARD EngineResult fps_game_interpolate_state(
    const FpsGame *previous, const FpsGame *current, float alpha, FpsGame *out_render);
void fps_game_module_set_render_alpha(FpsGameModule *module, float alpha);
const FpsGame *fps_game_module_render_state(FpsGameModule *module);
#endif
