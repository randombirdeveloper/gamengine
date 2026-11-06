#ifndef GAME_FPS_MINIMAP_FLOORPLAN_DEFS_H
#define GAME_FPS_MINIMAP_FLOORPLAN_DEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "game/fps_defs.h"
#include "game/fps_hospital_defs.h"
#include "math/vec2.h"
#include "math/vec4.h"
#include "ui/ui_defs.h"

#define FPS_MINIMAP_FP_ROOM_NORMAL_COLOR ((Vec4){ 0.07f, 0.11f, 0.15f, 0.72f })
#define FPS_MINIMAP_FP_ROOM_CURRENT_COLOR ((Vec4){ 0.12f, 0.24f, 0.35f, 0.85f })
#define FPS_MINIMAP_FP_ROOM_BORDER_COLOR ((Vec4){ 0.25f, 0.42f, 0.52f, 0.65f })
#define FPS_MINIMAP_FP_DOOR_OPEN_COLOR ((Vec4){ 0.20f, 0.92f, 0.42f, 0.95f })
#define FPS_MINIMAP_FP_DOOR_CLOSED_COLOR ((Vec4){ 0.92f, 0.72f, 0.20f, 0.95f })
#define FPS_MINIMAP_FP_DOOR_LOCKED_COLOR ((Vec4){ 0.95f, 0.22f, 0.22f, 1.0f })
#define FPS_MINIMAP_FP_TICK_COLOR ((Vec4){ 0.35f, 0.55f, 0.68f, 0.75f })
#define FPS_MINIMAP_FP_GRID_RING_COLOR ((Vec4){ 0.16f, 0.24f, 0.30f, 0.40f })

#define FPS_MINIMAP_FP_DOOR_SIZE 4.0f
#define FPS_MINIMAP_FP_DOOR_HALF 2.0f
#define FPS_MINIMAP_FP_TICK_LEN 4.0f
#define FPS_MINIMAP_FP_TICK_THICK 1.0f
#define FPS_MINIMAP_FP_BORDER_THICK 1.0f
#define FPS_MINIMAP_FP_RING_THICK 1.0f
#define FPS_MINIMAP_FP_INSET 2.0f
#define FPS_MINIMAP_FP_RING_RATIO 0.5f

#define FPS_MINIMAP_FP_RADAR_DEFAULT_RANGE 35.0f
#define FPS_MINIMAP_FP_MIN_DIM 4.0f

typedef struct FpsMinimapRoomBox {
    UiRect rect;
    bool is_visible;
    bool is_current;
    uint32_t room_index;
} FpsMinimapRoomBox;

typedef struct FpsMinimapDoorMark {
    Vec2 pos;
    bool is_open;
    bool is_locked;
    bool is_visible;
    uint32_t door_index;
} FpsMinimapDoorMark;

typedef struct FpsMinimapFloorplan {
    UiRect minimap_rect;
    Vec2 center;
    float radius;
    float radar_range;
    float player_yaw;
    uint32_t current_room_index;
    uint32_t room_count;
    uint32_t door_count;
    FpsMinimapRoomBox rooms[FPS_HOSPITAL_ROOM_COUNT];
    FpsMinimapDoorMark doors[FPS_HOSPITAL_DOOR_COUNT];
} FpsMinimapFloorplan;

#endif
