#ifndef GAME_FPS_GAME_MODULE_PRESENTATION_H
#define GAME_FPS_GAME_MODULE_PRESENTATION_H
#include "game/fps_game_module.h"
ENGINE_NODISCARD EngineResult fps_game_module_update_terminal(FpsGameModule *module, float delta_time);
ENGINE_NODISCARD EngineResult fps_game_module_dispatch_feedback(FpsGameModule *module);
#endif
