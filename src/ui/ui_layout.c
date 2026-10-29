#include "ui/ui_layout.h"
#include <string.h>

ENGINE_NODISCARD EngineResult ui_layout_transform_default(
    UiTransform *out_transform)
{
    if (out_transform == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_transform, (int)UI_U32_ZERO, sizeof(UiTransform));
    out_transform->anchor_min = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ZERO);
    out_transform->anchor_max = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ZERO);
    out_transform->pivot = vec2_create(UI_FLOAT_ZERO, UI_FLOAT_ZERO);
    out_transform->rect = (UiRect){ UI_FLOAT_ZERO, UI_FLOAT_ZERO, UI_FLOAT_ZERO, UI_FLOAT_ZERO };
    out_transform->layout_dir = UI_LAYOUT_DIR_NONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_layout_compute_rect(
    const UiTransform *transform,
    UiRect parent_rect,
    UiRect *out_rect)
{
    if (transform == NULL || out_rect == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float ax1 = parent_rect.x + (transform->anchor_min.x * parent_rect.width);
    float ay1 = parent_rect.y + (transform->anchor_min.y * parent_rect.height);
    float ax2 = parent_rect.x + (transform->anchor_max.x * parent_rect.width);
    float ay2 = parent_rect.y + (transform->anchor_max.y * parent_rect.height);

    float w = UI_FLOAT_ZERO;
    float x = UI_FLOAT_ZERO;
    if (transform->anchor_min.x == transform->anchor_max.x) {
        w = transform->rect.width;
        x = ax1 + transform->rect.x - (transform->pivot.x * w);
    } else {
        w = (ax2 - ax1) + transform->rect.width;
        x = ax1 + transform->rect.x;
    }

    float h = UI_FLOAT_ZERO;
    float y = UI_FLOAT_ZERO;
    if (transform->anchor_min.y == transform->anchor_max.y) {
        h = transform->rect.height;
        y = ay1 + transform->rect.y - (transform->pivot.y * h);
    } else {
        h = (ay2 - ay1) + transform->rect.height;
        y = ay1 + transform->rect.y;
    }

    out_rect->x = x;
    out_rect->y = y;
    out_rect->width = w;
    out_rect->height = h;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_layout_arrange_children(
    UiLayoutDirection dir,
    UiRect container_rect,
    float spacing,
    UiMargins padding,
    UiRect *child_rects,
    uint32_t count)
{
    if (count == UI_U32_ZERO || dir == UI_LAYOUT_DIR_NONE) {
        return ENGINE_RESULT_OK;
    }
    if (child_rects == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (dir == UI_LAYOUT_DIR_HORIZONTAL) {
        float cur_x = container_rect.x + padding.left;
        float top_y = container_rect.y + padding.top;
        for (uint32_t i = UI_U32_ZERO; i < count; ++i) {
            child_rects[i].x = cur_x;
            child_rects[i].y = top_y;
            cur_x += child_rects[i].width + spacing;
        }
    } else if (dir == UI_LAYOUT_DIR_VERTICAL) {
        float left_x = container_rect.x + padding.left;
        float cur_y = container_rect.y + padding.top;
        for (uint32_t i = UI_U32_ZERO; i < count; ++i) {
            child_rects[i].x = left_x;
            child_rects[i].y = cur_y;
            cur_y += child_rects[i].height + spacing;
        }
    }
    return ENGINE_RESULT_OK;
}

bool ui_layout_rect_contains_point(
    UiRect rect,
    Vec2 point)
{
    return (point.x >= rect.x && point.x <= (rect.x + rect.width) &&
            point.y >= rect.y && point.y <= (rect.y + rect.height));
}
