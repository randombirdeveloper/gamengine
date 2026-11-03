#ifndef GAME_FPS_INPUT_H
#define GAME_FPS_INPUT_H

#include "game/fps_game_module.h"
#include "game/fps_input_defs.h"

typedef struct FpsInputSettings {
    float mouse_sensitivity;
    float turn_speed_degrees;
    float interaction_distance;
} FpsInputSettings;

ENGINE_NODISCARD EngineResult fps_input_initialize(FpsGameModule *module);
ENGINE_NODISCARD EngineResult fps_input_read(FpsGameModule *module, float delta_time, FpsGameInput *out_input);
ENGINE_NODISCARD EngineResult fps_input_apply(FpsGameModule *module, const FpsGameInput *input);
ENGINE_NODISCARD EngineResult fps_input_application(FpsGameModule *module);

#endif
