#include "editor/editor_physics_debug.h"
#include <stdlib.h>
#include <string.h>

EngineResult editor_physics_debug_init(
    EditorPhysicsDebug *dbg)
{
    if (dbg == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(dbg, (int)PHYSICS_DEBUG_ZERO_SZ, sizeof(EditorPhysicsDebug));
    dbg->is_enabled = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_physics_debug_set_enabled(
    EditorPhysicsDebug *dbg,
    bool enabled)
{
    if (dbg == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dbg->is_enabled = enabled;
    return ENGINE_RESULT_OK;
}

bool editor_physics_debug_is_enabled(
    const EditorPhysicsDebug *dbg)
{
    return (dbg != NULL) && dbg->is_enabled;
}

uint32_t editor_physics_debug_get_body_color(
    BodyDebugType body_type)
{
    if (body_type == BODY_DEBUG_TRIGGER) {
        return PHYSICS_DEBUG_COLOR_TRIGGER;
    }
    if (body_type == BODY_DEBUG_DYNAMIC) {
        return PHYSICS_DEBUG_COLOR_DYNAMIC;
    }
    return PHYSICS_DEBUG_COLOR_STATIC;
}

EngineResult editor_physics_debug_draw_line(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x0,
    int32_t y0,
    int32_t x1,
    int32_t y1,
    uint32_t color)
{
    if (pixels == NULL || fb_w == PHYSICS_DEBUG_ZERO_U32 || fb_h == PHYSICS_DEBUG_ZERO_U32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    int32_t dx = abs(x1 - x0);
    int32_t sx = (x0 < x1) ? PHYSICS_DEBUG_ONE_I32 : -PHYSICS_DEBUG_ONE_I32;
    int32_t dy = -abs(y1 - y0);
    int32_t sy = (y0 < y1) ? PHYSICS_DEBUG_ONE_I32 : -PHYSICS_DEBUG_ONE_I32;
    int32_t err = dx + dy;

    while (true) {
        if (x0 >= PHYSICS_DEBUG_ZERO_I32 && x0 < (int32_t)fb_w && y0 >= PHYSICS_DEBUG_ZERO_I32 && y0 < (int32_t)fb_h) {
            pixels[(size_t)y0 * (size_t)fb_w + (size_t)x0] = color;
        }
        if (x0 == x1 && y0 == y1) {
            break;
        }
        int32_t e2 = err + err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_physics_debug_draw_box2d(
    EditorPhysicsDebug *dbg,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t min_x,
    int32_t min_y,
    int32_t max_x,
    int32_t max_y,
    BodyDebugType body_type)
{
    if (dbg == NULL || !dbg->is_enabled) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t col = editor_physics_debug_get_body_color(body_type);
    EngineResult res = editor_physics_debug_draw_line(pixels, fb_w, fb_h, min_x, min_y, max_x, min_y, col);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = editor_physics_debug_draw_line(pixels, fb_w, fb_h, max_x, min_y, max_x, max_y, col);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = editor_physics_debug_draw_line(pixels, fb_w, fb_h, max_x, max_y, min_x, max_y, col);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = editor_physics_debug_draw_line(pixels, fb_w, fb_h, min_x, max_y, min_x, min_y, col);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    dbg->drawn_colliders_count += PHYSICS_DEBUG_ONE_I32;
    return ENGINE_RESULT_OK;
}

EngineResult editor_physics_debug_draw_circle2d(
    EditorPhysicsDebug *dbg,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t cx,
    int32_t cy,
    int32_t radius,
    BodyDebugType body_type)
{
    if (dbg == NULL || !dbg->is_enabled || pixels == NULL || radius <= PHYSICS_DEBUG_ZERO_I32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t col = editor_physics_debug_get_body_color(body_type);
    int32_t x = radius;
    int32_t y = PHYSICS_DEBUG_ZERO_I32;
    int32_t err = PHYSICS_DEBUG_ZERO_I32;

    while (x >= y) {
        int32_t pts[PHYSICS_DEBUG_OCTANT_POINTS][PHYSICS_DEBUG_AXIS_POINTS] = {
            {cx + x, cy + y}, {cx + y, cy + x},
            {cx - y, cy + x}, {cx - x, cy + y},
            {cx - x, cy - y}, {cx - y, cy - x},
            {cx + y, cy - x}, {cx + x, cy - y}
        };
        for (size_t i = PHYSICS_DEBUG_ZERO_SZ; i < PHYSICS_DEBUG_OCTANT_POINTS; i += PHYSICS_DEBUG_ONE_SZ) {
            int32_t px = pts[i][PHYSICS_DEBUG_ZERO_SZ];
            int32_t py = pts[i][PHYSICS_DEBUG_ONE_SZ];
            if (px >= PHYSICS_DEBUG_ZERO_I32 && px < (int32_t)fb_w && py >= PHYSICS_DEBUG_ZERO_I32 && py < (int32_t)fb_h) {
                pixels[(size_t)py * (size_t)fb_w + (size_t)px] = col;
            }
        }
        if (err <= PHYSICS_DEBUG_ZERO_I32) {
            y += PHYSICS_DEBUG_ONE_I32;
            err += (y + y) + PHYSICS_DEBUG_ONE_I32;
        }
        if (err > PHYSICS_DEBUG_ZERO_I32) {
            x -= PHYSICS_DEBUG_ONE_I32;
            err -= (x + x) + PHYSICS_DEBUG_ONE_I32;
        }
    }
    dbg->drawn_colliders_count += PHYSICS_DEBUG_ONE_I32;
    return ENGINE_RESULT_OK;
}
