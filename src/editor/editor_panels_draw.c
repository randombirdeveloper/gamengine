#include "editor/editor_panels_draw.h"
#include "editor/editor_font.h"

static void panels_fill_rect(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t rx,
    int32_t ry,
    int32_t rw,
    int32_t rh,
    uint32_t color)
{
    int32_t x0 = (rx < PANELS_DRAW_ZERO_I32) ? PANELS_DRAW_ZERO_I32 : rx;
    int32_t y0 = (ry < PANELS_DRAW_ZERO_I32) ? PANELS_DRAW_ZERO_I32 : ry;
    int32_t x1 = (rx + rw > (int32_t)fb_w) ? (int32_t)fb_w : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)fb_h) ? (int32_t)fb_h : (ry + rh);
    for (int32_t py = y0; py < y1; py += PANELS_DRAW_ONE_I32) {
        size_t row = (size_t)py * (size_t)fb_w;
        for (int32_t px = x0; px < x1; px += PANELS_DRAW_ONE_I32) {
            pixels[row + (size_t)px] = color;
        }
    }
}

static void draw_header(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect,
    const char *title,
    uint32_t accent_color)
{
    int32_t rx = (int32_t)rect->x;
    int32_t ry = (int32_t)rect->y;
    int32_t rw = (int32_t)rect->width;
    panels_fill_rect(pixels, fb_w, fb_h, rx, ry, rw, PANELS_DRAW_HEADER_HEIGHT, PANELS_COLOR_HEADER_BG);
    panels_fill_rect(pixels, fb_w, fb_h, rx, ry, rw, PANELS_DRAW_BORDER_THICK, accent_color);
    panels_fill_rect(pixels, fb_w, fb_h, rx, ry + PANELS_DRAW_HEADER_HEIGHT - PANELS_DRAW_BORDER_THICK, rw, PANELS_DRAW_BORDER_THICK, PANELS_COLOR_HEADER_BORDER);
    editor_font_draw_string(pixels, fb_w, fb_h, title, rx + PANELS_DRAW_PAD_X, ry + PANELS_DRAW_PAD_Y, PANELS_COLOR_HEADER_TEXT, PANELS_DRAW_FONT_SCALE);
}

void editor_panels_draw_hierarchy(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect,
    uint32_t selected_index)
{
    if (pixels == NULL || rect == NULL) {
        return;
    }
    static const char *NODES[PANELS_TOTAL_HIERARCHY_ITEMS] = {
        PANELS_STR_NODE_ROOT,
        PANELS_STR_NODE_CAM,
        PANELS_STR_NODE_PLAYER,
        PANELS_STR_NODE_MAP,
        PANELS_STR_NODE_LIGHT,
        PANELS_STR_NODE_SPAWN
    };
    draw_header(pixels, fb_w, fb_h, rect, PANELS_STR_HIERARCHY, PANELS_COLOR_ACCENT_BLUE);
    int32_t rx = (int32_t)rect->x;
    int32_t ry = (int32_t)rect->y + PANELS_DRAW_HEADER_HEIGHT + PANELS_DRAW_PAD_Y;
    int32_t rw = (int32_t)rect->width;

    for (size_t i = PANELS_DRAW_ZERO_SZ; i < PANELS_TOTAL_HIERARCHY_ITEMS; i += PANELS_DRAW_ONE_SZ) {
        int32_t row_y = ry + ((int32_t)i * (PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_PAD_Y));
        if (i == (size_t)selected_index) {
            panels_fill_rect(pixels, fb_w, fb_h, rx + PANELS_DRAW_ONE_I32, row_y - PANELS_DRAW_ONE_I32, rw - PANELS_DRAW_TWO_I32, PANELS_DRAW_ROW_HEIGHT, PANELS_COLOR_ROW_SELECT);
            editor_font_draw_string(pixels, fb_w, fb_h, NODES[i], rx + PANELS_DRAW_PAD_X, row_y, PANELS_COLOR_HEADER_TEXT, PANELS_DRAW_FONT_SCALE);
        } else {
            editor_font_draw_string(pixels, fb_w, fb_h, NODES[i], rx + PANELS_DRAW_PAD_X, row_y, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
        }
    }
}

void editor_panels_draw_inspector(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect,
    uint32_t selected_index,
    EditorMode mode)
{
    if (pixels == NULL || rect == NULL) {
        return;
    }
    (void)selected_index;
    draw_header(pixels, fb_w, fb_h, rect, PANELS_STR_INSPECTOR, PANELS_COLOR_ACCENT_BLUE);
    int32_t rx = (int32_t)rect->x + PANELS_DRAW_PAD_X;
    int32_t ry = (int32_t)rect->y + PANELS_DRAW_HEADER_HEIGHT + PANELS_DRAW_PAD_Y;

    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_SEC_TRANSFORM, rx, ry, PANELS_COLOR_TEXT_KEYWORD, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    const char *pos_str = (mode == EDITOR_MODE_3D) ? PANELS_STR_POS_3D : PANELS_STR_POS_2D;
    editor_font_draw_string(pixels, fb_w, fb_h, pos_str, rx, ry, PANELS_COLOR_TEXT_VALUE, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_ROT, rx, ry, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_SCALE, rx, ry, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_PAD_Y;

    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_SEC_CONTROLLER, rx, ry, PANELS_COLOR_TEXT_KEYWORD, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_CTRL_MODE, rx, ry, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_CTRL_SPEED, rx, ry, PANELS_COLOR_TEXT_VALUE, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_CTRL_STAMINA, rx, ry, PANELS_COLOR_LOG_INFO, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_PAD_Y;

    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_SEC_INVENTORY, rx, ry, PANELS_COLOR_TEXT_KEYWORD, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_INV_SLOTS, rx, ry, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_INV_WEIGHT, rx, ry, PANELS_COLOR_TEXT_VALUE, PANELS_DRAW_FONT_SCALE);
}

void editor_panels_draw_assets(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect)
{
    if (pixels == NULL || rect == NULL) {
        return;
    }
    static const char *ASSETS[PANELS_TOTAL_ASSET_ITEMS] = {
        PANELS_STR_ASSET_DIR_SCENES,
        PANELS_STR_ASSET_DIR_TEXTURES,
        PANELS_STR_ASSET_DIR_SCRIPTS,
        PANELS_STR_ASSET_FILE_SCENE,
        PANELS_STR_ASSET_FILE_BP,
        PANELS_STR_ASSET_FILE_TEX
    };
    draw_header(pixels, fb_w, fb_h, rect, PANELS_STR_ASSETS, PANELS_COLOR_TEXT_DIM);
    int32_t rx = (int32_t)rect->x + PANELS_DRAW_PAD_X;
    int32_t ry = (int32_t)rect->y + PANELS_DRAW_HEADER_HEIGHT + PANELS_DRAW_PAD_Y;

    for (size_t i = PANELS_DRAW_ZERO_SZ; i < PANELS_TOTAL_ASSET_ITEMS; i += PANELS_DRAW_ONE_SZ) {
        int32_t row_y = ry + ((int32_t)i * PANELS_DRAW_ROW_HEIGHT);
        uint32_t col = (i < PANELS_DRAW_TOTAL_DIR_ITEMS_COUNT) ? PANELS_COLOR_TAG_DIR : PANELS_COLOR_TAG_FILE;
        editor_font_draw_string(pixels, fb_w, fb_h, ASSETS[i], rx, row_y, col, PANELS_DRAW_FONT_SCALE);
    }
}

void editor_panels_draw_console(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect)
{
    if (pixels == NULL || rect == NULL) {
        return;
    }
    static const char *LOGS[PANELS_TOTAL_LOG_ITEMS] = {
        PANELS_STR_LOG_INIT,
        PANELS_STR_LOG_VIEW,
        PANELS_STR_LOG_ENT,
        PANELS_STR_LOG_KEYS
    };
    draw_header(pixels, fb_w, fb_h, rect, PANELS_STR_CONSOLE, PANELS_COLOR_TEXT_DIM);
    int32_t rx = (int32_t)rect->x + PANELS_DRAW_PAD_X;
    int32_t ry = (int32_t)rect->y + PANELS_DRAW_HEADER_HEIGHT + PANELS_DRAW_PAD_Y;

    for (size_t i = PANELS_DRAW_ZERO_SZ; i < PANELS_TOTAL_LOG_ITEMS; i += PANELS_DRAW_ONE_SZ) {
        int32_t row_y = ry + ((int32_t)i * PANELS_DRAW_ROW_HEIGHT);
        editor_font_draw_string(pixels, fb_w, fb_h, LOGS[i], rx, row_y, PANELS_COLOR_LOG_INFO, PANELS_DRAW_FONT_SCALE);
    }
}

void editor_panels_draw_cursor(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t mouse_x,
    int32_t mouse_y)
{
    if (pixels == NULL || mouse_x < PANELS_DRAW_ZERO_I32 || mouse_y < PANELS_DRAW_ZERO_I32 ||
        mouse_x >= (int32_t)fb_w || mouse_y >= (int32_t)fb_h) {
        return;
    }
    static const int32_t CURSOR_OFFSETS[PANELS_CURSOR_POINTS_COUNT][PANELS_DRAW_TWO_I32] = {
        {PANELS_DRAW_ZERO_I32, PANELS_DRAW_ZERO_I32},
        {PANELS_DRAW_ZERO_I32, PANELS_DRAW_ONE_I32},
        {PANELS_DRAW_ZERO_I32, PANELS_DRAW_TWO_I32},
        {PANELS_DRAW_ZERO_I32, PANELS_DRAW_THREE_I32},
        {PANELS_DRAW_ZERO_I32, PANELS_DRAW_FOUR_I32},
        {PANELS_DRAW_ZERO_I32, PANELS_DRAW_FIVE_I32},
        {PANELS_DRAW_ZERO_I32, PANELS_DRAW_SIX_I32},
        {PANELS_DRAW_ZERO_I32, PANELS_DRAW_SEVEN_I32},
        {PANELS_DRAW_ONE_I32, PANELS_DRAW_ONE_I32},
        {PANELS_DRAW_ONE_I32, PANELS_DRAW_TWO_I32},
        {PANELS_DRAW_ONE_I32, PANELS_DRAW_THREE_I32},
        {PANELS_DRAW_ONE_I32, PANELS_DRAW_FOUR_I32},
        {PANELS_DRAW_ONE_I32, PANELS_DRAW_FIVE_I32},
        {PANELS_DRAW_TWO_I32, PANELS_DRAW_TWO_I32},
        {PANELS_DRAW_TWO_I32, PANELS_DRAW_THREE_I32},
        {PANELS_DRAW_TWO_I32, PANELS_DRAW_FOUR_I32}
    };
    for (size_t i = PANELS_DRAW_ZERO_SZ; i < PANELS_CURSOR_POINTS_COUNT; i += PANELS_DRAW_ONE_SZ) {
        int32_t px = mouse_x + CURSOR_OFFSETS[i][PANELS_DRAW_ZERO_I32];
        int32_t py = mouse_y + CURSOR_OFFSETS[i][PANELS_DRAW_ONE_I32];
        if (px >= PANELS_DRAW_ZERO_I32 && px < (int32_t)fb_w && py >= PANELS_DRAW_ZERO_I32 && py < (int32_t)fb_h) {
            pixels[(size_t)py * (size_t)fb_w + (size_t)px] = PANELS_COLOR_CURSOR_BODY;
        }
    }
}
