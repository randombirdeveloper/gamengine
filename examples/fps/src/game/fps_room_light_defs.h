#ifndef GAME_FPS_ROOM_LIGHT_DEFS_H
#define GAME_FPS_ROOM_LIGHT_DEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "game/fps_hospital_defs.h"
#include "math/vec3.h"

#define FPS_ROOM_LIGHT_COUNT FPS_HOSPITAL_ROOM_COUNT
#define FPS_ROOM_LIGHT_DEFAULT_LIT true
#define FPS_ROOM_LIGHT_DEFAULT_AMBIENT 1.0f
#define FPS_ROOM_LIGHT_LIT_AMBIENT 1.0f
#define FPS_ROOM_LIGHT_DARK_AMBIENT 0.0f
#define FPS_ROOM_LIGHT_TRANSITION_SPEED 8.0f
#define FPS_ROOM_LIGHT_SWITCH_DEFAULT_REACH 2.5f

#define FPS_ROOM_LIGHT_F32_ZERO 0.0f
#define FPS_ROOM_LIGHT_F32_ONE 1.0f
#define FPS_ROOM_LIGHT_EPSILON 0.001f
#define FPS_ROOM_LIGHT_SWITCH_HEIGHT (1.4f)
#define FPS_ROOM_LIGHT_SWITCH_HALF_WIDTH (0.12f)
#define FPS_ROOM_LIGHT_SWITCH_HALF_HEIGHT (0.20f)
#define FPS_ROOM_LIGHT_SWITCH_HALF_DEPTH (0.08f * FPS_F32_HALF)

typedef struct FpsRoomLightManager {
    bool is_lit[FPS_ROOM_LIGHT_COUNT];
    float ambient[FPS_ROOM_LIGHT_COUNT];
    bool is_broken[FPS_ROOM_LIGHT_COUNT];
    Vec3 lamp_positions[FPS_ROOM_LIGHT_COUNT];
    Vec3 lamp_half_extents;
    Vec3 switch_positions[FPS_ROOM_LIGHT_COUNT];
    Vec3 switch_half_extents[FPS_ROOM_LIGHT_COUNT];
    uint32_t room_count;
} FpsRoomLightManager;

#endif
