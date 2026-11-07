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
    bool throw_smoke;
    bool weapon_trick;
    bool throw_weapon;
    bool throw_rock;
    bool change_stance;
    uint32_t stance;
    bool aim_held;
    bool aim_pressed_edge;
    int32_t zoom_step;
    bool zoom_cycle_edge;
    bool hold_breath;
    bool binoculars_toggle;
    bool binoculars_mode;
    bool flashlight_toggle;
} FpsGameInput;

#endif
