#include "game/fps_minimap_floorplan.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

static bool clip_box_to_rect(UiRect src, UiRect boundary, float inset, float min_dim, UiRect *out_clipped)
{
    float left = math_max_f32(src.x, boundary.x + inset);
    float top = math_max_f32(src.y, boundary.y + inset);
    float right = math_min_f32(src.x + src.width, boundary.x + boundary.width - inset);
    float bottom = math_min_f32(src.y + src.height, boundary.y + boundary.height - inset);
    if (right <= left + min_dim || bottom <= top + min_dim) {
        return false;
    }
    out_clipped->x = left;
    out_clipped->y = top;
    out_clipped->width = right - left;
    out_clipped->height = bottom - top;
    return true;
}

EngineResult fps_minimap_floorplan_compute(
    const FpsRenderSnapshot *snapshot,
    const FpsHospital *hospital,
    UiRect minimap_rect,
    float radar_range,
    FpsMinimapFloorplan *out_plan)
{
    if (snapshot == NULL || hospital == NULL || out_plan == NULL ||
        radar_range <= FPS_F32_ZERO ||
        minimap_rect.width <= FPS_MINIMAP_FP_MIN_DIM ||
        minimap_rect.height <= FPS_MINIMAP_FP_MIN_DIM) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_plan, (int)INDEX_FIRST, sizeof(FpsMinimapFloorplan));

    float half_w = minimap_rect.width * FPS_F32_HALF;
    float half_h = minimap_rect.height * FPS_F32_HALF;
    out_plan->minimap_rect = minimap_rect;
    out_plan->center = (Vec2){ minimap_rect.x + half_w, minimap_rect.y + half_h };
    out_plan->radius = math_min_f32(half_w, half_h);
    out_plan->radar_range = radar_range;
    out_plan->player_yaw = math_deg_to_rad_f32(snapshot->player.yaw_degrees);
    out_plan->room_count = FPS_HOSPITAL_ROOM_COUNT;
    out_plan->door_count = FPS_HOSPITAL_DOOR_COUNT;

    Vec3 ppos = snapshot->player.position;
    uint32_t cur_room = FPS_U32_ZERO;
    engine_result_ignore(fps_hospital_get_room_by_position(hospital, ppos, &cur_room));
    out_plan->current_room_index = cur_room;

    for (uint32_t i = INDEX_FIRST; i < FPS_HOSPITAL_ROOM_COUNT; ++i) {
        const FpsHospitalRoom *r = &hospital->rooms[i];
        float min_wx = r->center.x - r->extents.x;
        float max_wx = r->center.x + r->extents.x;
        float min_wz = r->center.z - r->extents.z;
        float max_wz = r->center.z + r->extents.z;

        float sx1 = out_plan->center.x + ((min_wx - ppos.x) / radar_range) * out_plan->radius;
        float sx2 = out_plan->center.x + ((max_wx - ppos.x) / radar_range) * out_plan->radius;
        float sy1 = out_plan->center.y + ((min_wz - ppos.z) / radar_range) * out_plan->radius;
        float sy2 = out_plan->center.y + ((max_wz - ppos.z) / radar_range) * out_plan->radius;

        UiRect raw = {
            math_min_f32(sx1, sx2),
            math_min_f32(sy1, sy2),
            fabsf(sx2 - sx1),
            fabsf(sy2 - sy1)
        };
        UiRect clipped = {0};
        bool vis = clip_box_to_rect(raw, minimap_rect, FPS_MINIMAP_FP_INSET, FPS_MINIMAP_FP_MIN_DIM, &clipped);
        out_plan->rooms[i].rect = clipped;
        out_plan->rooms[i].is_visible = vis;
        out_plan->rooms[i].is_current = (i == cur_room);
        out_plan->rooms[i].room_index = i;
    }

    for (uint32_t d = INDEX_FIRST; d < FPS_HOSPITAL_DOOR_COUNT; ++d) {
        const FpsHospitalDoor *door = &hospital->doors[d];
        float dx = (door->position.x - ppos.x) / radar_range;
        float dz = (door->position.z - ppos.z) / radar_range;
        float dsx = out_plan->center.x + dx * out_plan->radius;
        float dsy = out_plan->center.y + dz * out_plan->radius;

        bool inside = (dsx >= minimap_rect.x + FPS_MINIMAP_FP_INSET &&
                       dsx <= minimap_rect.x + minimap_rect.width - FPS_MINIMAP_FP_INSET &&
                       dsy >= minimap_rect.y + FPS_MINIMAP_FP_INSET &&
                       dsy <= minimap_rect.y + minimap_rect.height - FPS_MINIMAP_FP_INSET);

        out_plan->doors[d].pos = (Vec2){ dsx, dsy };
        out_plan->doors[d].is_visible = inside;
        out_plan->doors[d].is_open = door->is_open;
        out_plan->doors[d].is_locked = door->is_locked;
        out_plan->doors[d].door_index = d;
    }

    return ENGINE_RESULT_OK;
}

static EngineResult draw_room_border(FpsUiRenderer *renderer, UiRect r, float thick, Vec4 col)
{
    EngineResult res = fps_ui_renderer_add_panel(renderer, r.x, r.y, r.width, thick, col, NULL);
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(renderer, r.x, r.y + r.height - thick, r.width, thick, col, NULL);
    }
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(renderer, r.x, r.y, thick, r.height, col, NULL);
    }
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(renderer, r.x + r.width - thick, r.y, thick, r.height, col, NULL);
    }
    return res;
}

static EngineResult draw_compass_ticks(FpsUiRenderer *renderer, const FpsMinimapFloorplan *plan)
{
    UiRect mr = plan->minimap_rect;
    float cx = plan->center.x;
    float cy = plan->center.y;
    EngineResult res = fps_ui_renderer_add_panel(
        renderer, cx - (FPS_MINIMAP_FP_TICK_THICK * FPS_F32_HALF), mr.y,
        FPS_MINIMAP_FP_TICK_THICK, FPS_MINIMAP_FP_TICK_LEN, FPS_MINIMAP_FP_TICK_COLOR, NULL);
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(
            renderer, cx - (FPS_MINIMAP_FP_TICK_THICK * FPS_F32_HALF), mr.y + mr.height - FPS_MINIMAP_FP_TICK_LEN,
            FPS_MINIMAP_FP_TICK_THICK, FPS_MINIMAP_FP_TICK_LEN, FPS_MINIMAP_FP_TICK_COLOR, NULL);
    }
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(
            renderer, mr.x, cy - (FPS_MINIMAP_FP_TICK_THICK * FPS_F32_HALF),
            FPS_MINIMAP_FP_TICK_LEN, FPS_MINIMAP_FP_TICK_THICK, FPS_MINIMAP_FP_TICK_COLOR, NULL);
    }
    if (engine_result_is_ok(res)) {
        res = fps_ui_renderer_add_panel(
            renderer, mr.x + mr.width - FPS_MINIMAP_FP_TICK_LEN, cy - (FPS_MINIMAP_FP_TICK_THICK * FPS_F32_HALF),
            FPS_MINIMAP_FP_TICK_LEN, FPS_MINIMAP_FP_TICK_THICK, FPS_MINIMAP_FP_TICK_COLOR, NULL);
    }
    return res;
}

EngineResult fps_minimap_floorplan_draw(
    FpsUiRenderer *renderer,
    const FpsMinimapFloorplan *plan)
{
    if (renderer == NULL || plan == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (uint32_t i = INDEX_FIRST; i < plan->room_count; ++i) {
        if (!plan->rooms[i].is_visible) {
            continue;
        }
        UiRect r = plan->rooms[i].rect;
        Vec4 fcol = plan->rooms[i].is_current ?
            FPS_MINIMAP_FP_ROOM_CURRENT_COLOR : FPS_MINIMAP_FP_ROOM_NORMAL_COLOR;
        EngineResult res = fps_ui_renderer_add_panel(renderer, r.x, r.y, r.width, r.height, fcol, NULL);
        if (engine_result_is_error(res)) {
            return res;
        }
        if (plan->rooms[i].is_current) {
            res = draw_room_border(renderer, r, FPS_MINIMAP_FP_BORDER_THICK, FPS_MINIMAP_FP_ROOM_BORDER_COLOR);
            if (engine_result_is_error(res)) {
                return res;
            }
        }
    }

    for (uint32_t d = INDEX_FIRST; d < plan->door_count; ++d) {
        if (!plan->doors[d].is_visible) {
            continue;
        }
        Vec4 dcol = plan->doors[d].is_locked ? FPS_MINIMAP_FP_DOOR_LOCKED_COLOR :
            (plan->doors[d].is_open ? FPS_MINIMAP_FP_DOOR_OPEN_COLOR : FPS_MINIMAP_FP_DOOR_CLOSED_COLOR);
        float dx = plan->doors[d].pos.x - FPS_MINIMAP_FP_DOOR_HALF;
        float dy = plan->doors[d].pos.y - FPS_MINIMAP_FP_DOOR_HALF;
        EngineResult res = fps_ui_renderer_add_panel(
            renderer, dx, dy, FPS_MINIMAP_FP_DOOR_SIZE, FPS_MINIMAP_FP_DOOR_SIZE, dcol, NULL);
        if (engine_result_is_error(res)) {
            return res;
        }
    }

    return draw_compass_ticks(renderer, plan);
}
