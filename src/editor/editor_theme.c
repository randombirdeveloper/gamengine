#include "editor/editor_theme.h"
#include <string.h>
#include "editor/editor_font.h"

void editor_theme_fill_rect(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    uint32_t color)
{
    if (pixels == NULL || w <= THEME_ZERO_I32 || h <= THEME_ZERO_I32) {
        return;
    }
    int32_t x0 = (x < THEME_ZERO_I32) ? THEME_ZERO_I32 : x;
    int32_t y0 = (y < THEME_ZERO_I32) ? THEME_ZERO_I32 : y;
    int32_t x1 = (x + w > (int32_t)fb_w) ? (int32_t)fb_w : (x + w);
    int32_t y1 = (y + h > (int32_t)fb_h) ? (int32_t)fb_h : (y + h);
    for (int32_t py = y0; py < y1; py += THEME_ONE_I32) {
        size_t row = (size_t)py * (size_t)fb_w;
        for (int32_t px = x0; px < x1; px += THEME_ONE_I32) {
            pixels[row + (size_t)px] = color;
        }
    }
}

void editor_theme_draw_tab(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x,
    int32_t y,
    int32_t w,
    const char *title,
    bool is_active)
{
    if (pixels == NULL || title == NULL) {
        return;
    }
    uint32_t bg_col = is_active ? THEME_COLOR_TAB_ACTIVE : THEME_COLOR_TAB_INACTIVE;
    uint32_t text_col = is_active ? THEME_COLOR_TEXT_PRIMARY : THEME_COLOR_TEXT_DIM;
    editor_theme_fill_rect(pixels, fb_w, fb_h, x, y, w, THEME_TAB_HEIGHT, bg_col);
    editor_theme_fill_rect(pixels, fb_w, fb_h, x + w - THEME_BORDER_THICK, y, THEME_BORDER_THICK, THEME_TAB_HEIGHT, THEME_COLOR_BORDER);
    if (is_active) {
        editor_theme_fill_rect(pixels, fb_w, fb_h, x, y + THEME_TAB_HEIGHT - THEME_ACCENT_LINE_THICK, w, THEME_ACCENT_LINE_THICK, THEME_COLOR_ACCENT_BLUE);
    }
    editor_font_draw_string(pixels, fb_w, fb_h, title, x + THEME_TAB_PAD_X, y + THEME_FOUR_I32, text_col, THEME_ONE_I32);
}

void editor_theme_draw_panel_frame(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect,
    const char *title,
    bool is_active)
{
    if (pixels == NULL || rect == NULL) {
        return;
    }
    int32_t rx = (int32_t)rect->x;
    int32_t ry = (int32_t)rect->y;
    int32_t rw = (int32_t)rect->width;
    int32_t rh = (int32_t)rect->height;

    editor_theme_fill_rect(pixels, fb_w, fb_h, rx, ry, rw, rh, THEME_COLOR_PANEL_BG);
    editor_theme_fill_rect(pixels, fb_w, fb_h, rx, ry, rw, THEME_TAB_HEIGHT, THEME_COLOR_PANEL_HEADER);
    editor_theme_fill_rect(pixels, fb_w, fb_h, rx, ry + THEME_TAB_HEIGHT - THEME_BORDER_THICK, rw, THEME_BORDER_THICK, THEME_COLOR_BORDER);
    editor_theme_fill_rect(pixels, fb_w, fb_h, rx, ry, THEME_BORDER_THICK, rh, THEME_COLOR_BORDER);
    editor_theme_fill_rect(pixels, fb_w, fb_h, rx + rw - THEME_BORDER_THICK, ry, THEME_BORDER_THICK, rh, THEME_COLOR_BORDER);
    editor_theme_fill_rect(pixels, fb_w, fb_h, rx, ry + rh - THEME_BORDER_THICK, rw, THEME_BORDER_THICK, THEME_COLOR_BORDER);

    if (title != NULL) {
        int32_t tab_w = editor_font_string_width(title, THEME_ONE_I32) + (THEME_TAB_PAD_X * THEME_TWO_I32);
        editor_theme_draw_tab(pixels, fb_w, fb_h, rx, ry, tab_w, title, is_active);
    }
}

void editor_theme_draw_input_box(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    const char *label,
    const char *value)
{
    if (pixels == NULL) {
        return;
    }
    int32_t label_w = (label != NULL) ? editor_font_string_width(label, THEME_ONE_I32) : THEME_ZERO_I32;
    if (label != NULL) {
        editor_font_draw_string(pixels, fb_w, fb_h, label, x, y + THEME_THREE_I32, THEME_COLOR_TEXT_DIM, THEME_ONE_I32);
    }
    int32_t box_x = x + label_w + THEME_TAB_PAD_X;
    int32_t box_w = w - label_w - THEME_TAB_PAD_X;
    if (box_w > THEME_FOUR_I32) {
        editor_theme_fill_rect(pixels, fb_w, fb_h, box_x, y, box_w, h, THEME_COLOR_INPUT_BG);
        editor_theme_fill_rect(pixels, fb_w, fb_h, box_x, y, box_w, THEME_BORDER_THICK, THEME_COLOR_INPUT_BORDER);
        editor_theme_fill_rect(pixels, fb_w, fb_h, box_x, y + h - THEME_BORDER_THICK, box_w, THEME_BORDER_THICK, THEME_COLOR_INPUT_BORDER);
        editor_theme_fill_rect(pixels, fb_w, fb_h, box_x, y, THEME_BORDER_THICK, h, THEME_COLOR_INPUT_BORDER);
        editor_theme_fill_rect(pixels, fb_w, fb_h, box_x + box_w - THEME_BORDER_THICK, y, THEME_BORDER_THICK, h, THEME_COLOR_INPUT_BORDER);
        if (value != NULL) {
            editor_font_draw_string(pixels, fb_w, fb_h, value, box_x + THEME_FOUR_I32, y + THEME_THREE_I32, THEME_COLOR_TEXT_PRIMARY, THEME_ONE_I32);
        }
    }
}

void editor_theme_draw_foldout_header(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x,
    int32_t y,
    int32_t w,
    const char *title,
    bool is_expanded)
{
    if (pixels == NULL || title == NULL) {
        return;
    }
    editor_theme_fill_rect(pixels, fb_w, fb_h, x, y, w, THEME_TAB_HEIGHT, THEME_COLOR_PANEL_HEADER);
    editor_theme_fill_rect(pixels, fb_w, fb_h, x, y + THEME_TAB_HEIGHT - THEME_BORDER_THICK, w, THEME_BORDER_THICK, THEME_COLOR_BORDER);
    const char *arrow = is_expanded ? THEME_STR_ARROW_EXPANDED : THEME_STR_ARROW_COLLAPSED;
    editor_font_draw_string(pixels, fb_w, fb_h, arrow, x + THEME_FOUR_I32, y + THEME_FOUR_I32, THEME_COLOR_TEXT_ACCENT, THEME_ONE_I32);
    int32_t arrow_w = editor_font_string_width(arrow, THEME_ONE_I32);
    editor_font_draw_string(pixels, fb_w, fb_h, title, x + THEME_FOUR_I32 + arrow_w, y + THEME_FOUR_I32, THEME_COLOR_TEXT_PRIMARY, THEME_ONE_I32);
}
