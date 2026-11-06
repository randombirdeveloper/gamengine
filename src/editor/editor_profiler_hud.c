#include "editor/editor_profiler_hud.h"
#include <stdio.h>
#include <string.h>
#include "editor/editor_font.h"

EngineResult editor_profiler_hud_init(
    EditorProfilerHud *hud)
{
    if (hud == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(hud, (int)PROFILER_ZERO_U32, sizeof(EditorProfilerHud));
    hud->current_fps = PROFILER_DEF_FPS;
    hud->frame_time_ms = PROFILER_DEF_FRAME_TIME_MS;
    hud->is_visible = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_profiler_hud_set_visible(
    EditorProfilerHud *hud,
    bool visible)
{
    if (hud == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    hud->is_visible = visible;
    return ENGINE_RESULT_OK;
}

bool editor_profiler_hud_is_visible(
    const EditorProfilerHud *hud)
{
    return (hud != NULL) && hud->is_visible;
}

EngineResult editor_profiler_hud_update_frame(
    EditorProfilerHud *hud,
    float delta_sec,
    uint32_t draw_calls,
    size_t active_bytes,
    size_t peak_bytes)
{
    if (hud == NULL || delta_sec <= PROFILER_ZERO_F32) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    hud->frame_time_ms = delta_sec * PROFILER_MS_PER_SEC;
    hud->current_fps = PROFILER_NUMERATOR_F32 / delta_sec;
    hud->draw_calls = draw_calls;
    hud->active_memory_kb = active_bytes / PROFILER_BYTES_PER_KB;
    hud->peak_memory_kb = peak_bytes / PROFILER_BYTES_PER_KB;
    return ENGINE_RESULT_OK;
}

EngineResult editor_profiler_hud_render(
    const EditorProfilerHud *hud,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    float pos_x,
    float pos_y)
{
    if (hud == NULL || !hud->is_visible || pixels == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    int32_t bx = (int32_t)pos_x;
    int32_t by = (int32_t)pos_y;
    int32_t bw = (int32_t)PROFILER_HUD_WIDTH;
    int32_t bh = (int32_t)PROFILER_HUD_HEIGHT;

    int32_t x0 = (bx < PROFILER_ZERO_I32) ? PROFILER_ZERO_I32 : bx;
    int32_t y0 = (by < PROFILER_ZERO_I32) ? PROFILER_ZERO_I32 : by;
    int32_t x1 = (bx + bw > (int32_t)fb_w) ? (int32_t)fb_w : (bx + bw);
    int32_t y1 = (by + bh > (int32_t)fb_h) ? (int32_t)fb_h : (by + bh);

    for (int32_t py = y0; py < y1; py += PROFILER_ONE_I32) {
        size_t row = (size_t)py * (size_t)fb_w;
        for (int32_t px = x0; px < x1; px += PROFILER_ONE_I32) {
            bool is_border = (px == bx || px == bx + bw - PROFILER_ONE_I32 ||
                              py == by || py == by + bh - PROFILER_ONE_I32);
            bool is_header = (py < by + (int32_t)PROFILER_ROW_HEIGHT + (int32_t)PROFILER_PAD_Y);
            uint32_t col = is_border ? PROFILER_COLOR_BORDER :
                           is_header ? PROFILER_COLOR_HEADER :
                           PROFILER_COLOR_BG;
            pixels[row + (size_t)px] = col;
        }
    }
    int32_t tx = bx + (int32_t)PROFILER_PAD_X;
    int32_t ty = by + (int32_t)PROFILER_PAD_Y;

    char frame_rate_buf[PROFILER_BUF_SIZE] = {0};
    char dc_buf[PROFILER_BUF_SIZE] = {0};
    char mem_buf[PROFILER_BUF_SIZE] = {0};
    (void)snprintf(frame_rate_buf, sizeof(frame_rate_buf), PROFILER_FMT_FPS, (double)hud->current_fps, (double)hud->frame_time_ms);
    (void)snprintf(dc_buf, sizeof(dc_buf), PROFILER_FMT_DRAWCALLS, hud->draw_calls);
    (void)snprintf(mem_buf, sizeof(mem_buf), PROFILER_FMT_MEM, (uint32_t)hud->active_memory_kb);

    editor_font_draw_string(pixels, fb_w, fb_h, PROFILER_STR_TITLE, tx, ty, PROFILER_COLOR_TEXT_ACCENT, PROFILER_ONE_I32);
    ty += (int32_t)PROFILER_ROW_HEIGHT + (int32_t)PROFILER_PAD_Y;
    editor_font_draw_string(pixels, fb_w, fb_h, frame_rate_buf, tx, ty, PROFILER_COLOR_TEXT_GOOD, PROFILER_ONE_I32);
    ty += (int32_t)PROFILER_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, dc_buf, tx, ty, PROFILER_COLOR_TEXT_PRIMARY, PROFILER_ONE_I32);
    ty += (int32_t)PROFILER_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, mem_buf, tx, ty, PROFILER_COLOR_TEXT_PRIMARY, PROFILER_ONE_I32);
    ty += (int32_t)PROFILER_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PROFILER_STR_PHYSICS, tx, ty, PROFILER_COLOR_TEXT_PRIMARY, PROFILER_ONE_I32);

    return ENGINE_RESULT_OK;
}
