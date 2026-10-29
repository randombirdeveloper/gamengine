#ifndef CHARACTER_CONTROLLER_H
#define CHARACTER_CONTROLLER_H

#include "gameplay/gameplay_defs.h"

EngineResult character_controller_get_default_config(
    CharacterControllerConfig *out_config);

EngineResult character_controller_init(
    CharacterControllerState *state,
    const CharacterControllerConfig *config);

EngineResult character_controller_update(
    CharacterControllerState *state,
    const CharacterControllerConfig *config,
    Vec3 input_dir,
    bool want_sprint,
    float delta_time);

EngineResult character_controller_jump(
    CharacterControllerState *state,
    float jump_force);

EngineResult character_controller_teleport(
    CharacterControllerState *state,
    Vec3 new_pos);

#endif
