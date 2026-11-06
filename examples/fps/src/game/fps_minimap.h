#ifndef GAME_FPS_MINIMAP_H
#define GAME_FPS_MINIMAP_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_minimap_defs.h"
#include "game/fps_render_snapshot.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "ui/ui_layout.h"

typedef struct FpsMinimapBlip {
    Vec2 screen_pos;
    uint32_t kind;
    uint32_t subtype;
    bool is_visible;
} FpsMinimapBlip;

typedef struct FpsMinimapRoomQuad {
    UiRect rect;
    bool is_cleared;
} FpsMinimapRoomQuad;

typedef struct FpsMinimapDoorLine {
    Vec2 p0;
    Vec2 p1;
    bool is_open;
    bool is_locked;
} FpsMinimapDoorLine;

typedef struct FpsMinimapFrame {
    UiRect bounds;
    Vec2 center;
    float radius;
    float player_yaw;
    Vec2 player_pos_norm;
    FpsMinimapRoomQuad rooms[FPS_MINIMAP_ROOM_MAX_COUNT];
    uint32_t room_count;
    FpsMinimapDoorLine doors[FPS_MINIMAP_DOOR_MAX_COUNT];
    uint32_t door_count;
    FpsMinimapBlip blips[FPS_MINIMAP_BLIP_MAX_COUNT];
    uint32_t blip_count;
} FpsMinimapFrame;

ENGINE_NODISCARD EngineResult fps_minimap_project_point(
    Vec3 world_pos,
    Vec3 player_pos,
    float range,
    UiRect map_rect,
    Vec2 *out_screen_pos,
    bool *out_in_bounds);

ENGINE_NODISCARD EngineResult fps_minimap_build_frame(
    const FpsRenderSnapshot *snapshot,
    UiRect bounds,
    FpsMinimapFrame *out_frame);

#endif
