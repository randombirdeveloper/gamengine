#ifndef GAME_FPS_INPUT_MENU_H
#define GAME_FPS_INPUT_MENU_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_game_module.h"

ENGINE_NODISCARD EngineResult fps_input_menu_process(
    FpsGameModule *module);

#endif
