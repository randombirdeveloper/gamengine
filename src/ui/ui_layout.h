#ifndef UI_UI_LAYOUT_H
#define UI_UI_LAYOUT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ui/ui_defs.h"

ENGINE_NODISCARD EngineResult ui_layout_transform_default(
    UiTransform *out_transform);

ENGINE_NODISCARD EngineResult ui_layout_compute_rect(
    const UiTransform *transform,
    UiRect parent_rect,
    UiRect *out_rect);

ENGINE_NODISCARD EngineResult ui_layout_arrange_children(
    UiLayoutDirection dir,
    UiRect container_rect,
    float spacing,
    UiMargins padding,
    UiRect *child_rects,
    uint32_t count);

bool ui_layout_rect_contains_point(
    UiRect rect,
    Vec2 point);

#endif
