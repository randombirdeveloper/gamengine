#ifndef GAME_FPS_INPUT_SETTINGS_H
#define GAME_FPS_INPUT_SETTINGS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"

typedef struct FpsGameModule FpsGameModule;

ENGINE_NODISCARD EngineResult fps_input_settings_process(FpsGameModule *module);

#endif
