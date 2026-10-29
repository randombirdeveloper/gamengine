#ifndef EDITOR_EDITOR_PHYSICS_DEBUG_H
#define EDITOR_EDITOR_PHYSICS_DEBUG_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_physics_debug_defs.h"

typedef struct EditorPhysicsDebug {
    bool is_enabled;
    uint32_t drawn_colliders_count;
} EditorPhysicsDebug;

ENGINE_NODISCARD EngineResult editor_physics_debug_init(
    EditorPhysicsDebug *dbg);

ENGINE_NODISCARD EngineResult editor_physics_debug_set_enabled(
    EditorPhysicsDebug *dbg,
    bool enabled);

ENGINE_NODISCARD bool editor_physics_debug_is_enabled(
    const EditorPhysicsDebug *dbg);

uint32_t editor_physics_debug_get_body_color(
    BodyDebugType body_type);

ENGINE_NODISCARD EngineResult editor_physics_debug_draw_line(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x0,
    int32_t y0,
    int32_t x1,
    int32_t y1,
    uint32_t color);

ENGINE_NODISCARD EngineResult editor_physics_debug_draw_box2d(
    EditorPhysicsDebug *dbg,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t min_x,
    int32_t min_y,
    int32_t max_x,
    int32_t max_y,
    BodyDebugType body_type);

ENGINE_NODISCARD EngineResult editor_physics_debug_draw_circle2d(
    EditorPhysicsDebug *dbg,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t cx,
    int32_t cy,
    int32_t radius,
    BodyDebugType body_type);

#endif
