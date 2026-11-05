#ifndef GAME_FPS_GAME_INPUT_TYPES_H
#define GAME_FPS_GAME_INPUT_TYPES_H

#include "game/fps_defs.h"

typedef struct FpsGameInput {
    float move_forward;
    float move_strafe;
    float look_yaw_degrees;
    float look_pitch_degrees;
    bool sprint;
    bool jump;
    bool fire;
    bool reload;
    uint32_t switch_slot;
    bool interact;
    bool throw_grenade;
    bool throw_flash;
    bool weapon_trick;
    bool throw_weapon;
    bool throw_rock;
    bool change_stance;
    uint32_t stance;
} FpsGameInput;

#endif
