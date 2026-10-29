#include "editor/editor_camera_preview.h"
#include <string.h>
#include "containers/handle_defs.h"
#include "editor/editor_font.h"

EngineResult editor_camera_preview_init(
    EditorCameraPreview *preview)
{
    if (preview == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(preview, (int)CAM_PREVIEW_ZERO_I32, sizeof(EditorCameraPreview));
    preview->is_active = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_camera_preview_set_active_camera(
    EditorCameraPreview *preview,
    Handle camera_entity,
    float fov,
    float aspect,
    float near_clip,
    float far_clip)
{
    if (preview == NULL || camera_entity.generation == HANDLE_INVALID_GENERATION) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    preview->camera_entity = camera_entity;
    preview->fov = fov;
    preview->aspect = aspect;
    preview->near_clip = near_clip;
    preview->far_clip = far_clip;
    preview->is_active = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_camera_preview_clear(
    EditorCameraPreview *preview)
{
    if (preview == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    preview->is_active = false;
    return ENGINE_RESULT_OK;
}

bool editor_camera_preview_is_active(
    const EditorCameraPreview *preview)
{
    return (preview != NULL) && preview->is_active;
}

EngineResult editor_camera_preview_compute_bounds(
    const EditorCameraPreview *preview,
    float vp_x,
    float vp_y,
    float vp_w,
    float vp_h,
    UiRect *out_rect)
{
    if (preview == NULL || out_rect == NULL || vp_w <= CAM_PREVIEW_WIDTH || vp_h <= CAM_PREVIEW_HEIGHT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_rect->x = vp_x + vp_w - CAM_PREVIEW_WIDTH - CAM_PREVIEW_MARGIN;
    out_rect->y = vp_y + vp_h - CAM_PREVIEW_HEIGHT - CAM_PREVIEW_MARGIN;
    out_rect->width = CAM_PREVIEW_WIDTH;
    out_rect->height = CAM_PREVIEW_HEIGHT;
    return ENGINE_RESULT_OK;
}

EngineResult editor_camera_preview_render(
    const EditorCameraPreview *preview,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *bounds)
{
    if (preview == NULL || !preview->is_active || pixels == NULL || bounds == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    int32_t bx = (int32_t)bounds->x;
    int32_t by = (int32_t)bounds->y;
    int32_t bw = (int32_t)bounds->width;
    int32_t bh = (int32_t)bounds->height;

    int32_t x0 = (bx < CAM_PREVIEW_ZERO_I32) ? CAM_PREVIEW_ZERO_I32 : bx;
    int32_t y0 = (by < CAM_PREVIEW_ZERO_I32) ? CAM_PREVIEW_ZERO_I32 : by;
    int32_t x1 = (bx + bw > (int32_t)fb_w) ? (int32_t)fb_w : (bx + bw);
    int32_t y1 = (by + bh > (int32_t)fb_h) ? (int32_t)fb_h : (by + bh);

    for (int32_t py = y0; py < y1; py += CAM_PREVIEW_ONE_I32) {
        size_t row = (size_t)py * (size_t)fb_w;
        for (int32_t px = x0; px < x1; px += CAM_PREVIEW_ONE_I32) {
            bool is_border = (px == bx || px == bx + bw - CAM_PREVIEW_ONE_I32 ||
                              py == by || py == by + bh - CAM_PREVIEW_ONE_I32);
            bool is_header = (py < by + (int32_t)CAM_PREVIEW_TITLE_H);
            uint32_t col = is_border ? CAM_PREVIEW_COLOR_BORDER :
                           is_header ? CAM_PREVIEW_COLOR_HEADER :
                           CAM_PREVIEW_COLOR_VIEW;
            pixels[row + (size_t)px] = col;
        }
    }
    editor_font_draw_string(
        pixels, fb_w, fb_h, CAM_PREVIEW_TITLE,
        bx + (int32_t)CAM_PREVIEW_MARGIN / CAM_PREVIEW_TWO_I32,
        by + CAM_PREVIEW_ONE_I32,
        CAM_PREVIEW_COLOR_TEXT,
        CAM_PREVIEW_ONE_I32);

    return ENGINE_RESULT_OK;
}
