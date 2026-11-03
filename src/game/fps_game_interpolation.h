#ifndef GAME_FPS_GAME_INTERPOLATION_H
#define GAME_FPS_GAME_INTERPOLATION_H
#include "game/fps_game_module.h"
#include "game/fps_render_snapshot.h"
ENGINE_NODISCARD EngineResult fps_game_interpolate_state(
    const FpsRenderSnapshot *previous, const FpsRenderSnapshot *current, float alpha, FpsRenderSnapshot *out_render);
void fps_game_module_set_render_alpha(FpsGameModule *module, float alpha);
const FpsRenderSnapshot *fps_game_module_render_state(FpsGameModule *module);
#endif
