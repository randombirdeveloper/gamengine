#include "editor/editor_drag_drop.h"
#include <string.h>
#include "editor/editor_font.h"

static void drag_fill_rect(
    uint32_t *pix,
    uint32_t w,
    uint32_t h,
    int32_t rx,
    int32_t ry,
    int32_t rw,
    int32_t rh,
    uint32_t col)
{
    int32_t x0 = (rx < DRAG_INT_ZERO) ? DRAG_INT_ZERO : rx;
    int32_t y0 = (ry < DRAG_INT_ZERO) ? DRAG_INT_ZERO : ry;
    int32_t x1 = (rx + rw > (int32_t)w) ? (int32_t)w : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)h) ? (int32_t)h : (ry + rh);
    for (int32_t py = y0; py < y1; ++py) {
        for (int32_t px = x0; px < x1; ++px) {
            pix[(size_t)py * (size_t)w + (size_t)px] = col;
        }
    }
}

EngineResult editor_drag_drop_init(EditorDragDrop *dd)
{
    if (dd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(dd, (int)DRAG_DROP_ZERO_SZ, sizeof(EditorDragDrop));
    dd->type = DRAG_DROP_TYPE_NONE;
    dd->threshold_px = DRAG_F32_DEFAULT_THRESHOLD;
    return ENGINE_RESULT_OK;
}

EngineResult editor_drag_drop_start(
    EditorDragDrop *dd,
    EditorDragDropType type,
    uint32_t payload_id,
    const char *label,
    float start_x,
    float start_y)
{
    if (dd == NULL || type == DRAG_DROP_TYPE_NONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dd->is_dragging = true;
    dd->type = type;
    dd->payload_id = payload_id;
    dd->start_x = start_x;
    dd->start_y = start_y;
    dd->current_x = start_x;
    dd->current_y = start_y;
    dd->delta_x = DRAG_F32_ZERO;
    dd->delta_y = DRAG_F32_ZERO;
    memset(dd->label, (int)DRAG_DROP_ZERO_SZ, DRAG_DROP_LABEL_MAX_LEN);
    if (label != NULL) {
        size_t len = strlen(label);
        size_t cap = DRAG_DROP_LABEL_MAX_LEN - DRAG_DROP_ONE_SZ;
        size_t copy_sz = (len > cap) ? cap : len;
        memcpy(dd->label, label, copy_sz);
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_drag_drop_update(
    EditorDragDrop *dd,
    float current_x,
    float current_y)
{
    if (dd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!dd->is_dragging) {
        return ENGINE_RESULT_OK;
    }
    dd->current_x = current_x;
    dd->current_y = current_y;
    dd->delta_x = current_x - dd->start_x;
    dd->delta_y = current_y - dd->start_y;
    return ENGINE_RESULT_OK;
}

EngineResult editor_drag_drop_drop(
    EditorDragDrop *dd,
    float drop_x,
    float drop_y,
    EditorDropTarget target,
    uint32_t *out_payload_id,
    EditorDragDropType *out_type)
{
    if (dd == NULL || out_payload_id == NULL || out_type == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!dd->is_dragging || target == DROP_TARGET_NONE) {
        dd->is_dragging = false;
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    dd->current_x = drop_x;
    dd->current_y = drop_y;
    *out_payload_id = dd->payload_id;
    *out_type = dd->type;
    dd->is_dragging = false;
    dd->type = DRAG_DROP_TYPE_NONE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_drag_drop_cancel(EditorDragDrop *dd)
{
    if (dd == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dd->is_dragging = false;
    dd->type = DRAG_DROP_TYPE_NONE;
    dd->delta_x = DRAG_F32_ZERO;
    dd->delta_y = DRAG_F32_ZERO;
    return ENGINE_RESULT_OK;
}

bool editor_drag_drop_is_active(const EditorDragDrop *dd)
{
    return (dd != NULL) && dd->is_dragging;
}

EngineResult editor_drag_drop_get_delta(
    const EditorDragDrop *dd,
    float *out_dx,
    float *out_dy)
{
    if (dd == NULL || out_dx == NULL || out_dy == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_dx = dd->delta_x;
    *out_dy = dd->delta_y;
    return ENGINE_RESULT_OK;
}

EngineResult editor_drag_drop_render_ghost(
    const EditorDragDrop *dd,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h)
{
    if (dd == NULL || pixels == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!dd->is_dragging) {
        return ENGINE_RESULT_OK;
    }
    int32_t gx = (int32_t)dd->current_x + DRAG_BADGE_OFFSET_X;
    int32_t gy = (int32_t)dd->current_y + DRAG_BADGE_OFFSET_Y;
    int32_t gw = DRAG_BADGE_WIDTH;
    int32_t gh = DRAG_BADGE_HEIGHT;

    drag_fill_rect(pixels, fb_w, fb_h, gx, gy, gw, gh, DRAG_COLOR_BADGE_BG);
    drag_fill_rect(pixels, fb_w, fb_h, gx, gy, gw, DRAG_INT_ONE, DRAG_COLOR_BADGE_BORDER);
    drag_fill_rect(pixels, fb_w, fb_h, gx, gy + gh - DRAG_INT_ONE, gw, DRAG_INT_ONE, DRAG_COLOR_BADGE_BORDER);
    drag_fill_rect(pixels, fb_w, fb_h, gx, gy, DRAG_INT_ONE, gh, DRAG_COLOR_BADGE_BORDER);
    drag_fill_rect(pixels, fb_w, fb_h, gx + gw - DRAG_INT_ONE, gy, DRAG_INT_ONE, gh, DRAG_COLOR_BADGE_BORDER);

    editor_font_draw_string(pixels, fb_w, fb_h, DRAG_ICON_PLUS, gx + DRAG_INT_SIX, gy + DRAG_INT_FOUR, DRAG_COLOR_ICON_PLUS, DRAG_FONT_SCALE);
    if (dd->label[DRAG_DROP_ZERO_SZ] != DRAG_CHAR_NULL) {
        editor_font_draw_string(pixels, fb_w, fb_h, dd->label, gx + DRAG_INT_TWENTY, gy + DRAG_INT_FOUR, DRAG_COLOR_BADGE_TEXT, DRAG_FONT_SCALE);
    }
    return ENGINE_RESULT_OK;
}
