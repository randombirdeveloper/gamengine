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
    uint32_t selected_index,
    uint32_t count)
{
    if (pixels == NULL || rect == NULL) {
        return;
    }
    static const char *NODES[PANELS_TOTAL_HIERARCHY_ITEMS] = {
        PANELS_STR_NODE_SCIENTIST,
        PANELS_STR_NODE_CANVAS,
        PANELS_STR_NODE_MAIN_CAM,
        PANELS_STR_NODE_DIR_LIGHT,
        PANELS_STR_NODE_FLY_CAM,
        PANELS_STR_NODE_NEW_OBJ1,
        PANELS_STR_NODE_NEW_OBJ2,
        PANELS_STR_NODE_NEW_OBJ3,
        PANELS_STR_NODE_NEW_OBJ4,
        PANELS_STR_NODE_NEW_OBJ5,
        PANELS_STR_NODE_NEW_OBJ6,
        PANELS_STR_NODE_NEW_OBJ7
    };
    draw_header(pixels, fb_w, fb_h, rect, PANELS_STR_HIERARCHY, PANELS_COLOR_ACCENT_BLUE);
    int32_t rx = (int32_t)rect->x;
    int32_t ry = (int32_t)rect->y + PANELS_DRAW_HEADER_HEIGHT + PANELS_DRAW_PAD_Y;
    int32_t rw = (int32_t)rect->width;
    size_t limit = (count > (uint32_t)PANELS_DRAW_ZERO_I32 && count <= (uint32_t)PANELS_TOTAL_HIERARCHY_ITEMS) ? (size_t)count : PANELS_BASE_HIERARCHY_ITEMS;

    for (size_t i = PANELS_DRAW_ZERO_SZ; i < limit; i += PANELS_DRAW_ONE_SZ) {
        int32_t row_y = ry + ((int32_t)i * (PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_ONE_I32));
        if (i == (size_t)selected_index) {
            panels_fill_rect(pixels, fb_w, fb_h, rx + PANELS_DRAW_ONE_I32, row_y - PANELS_DRAW_ONE_I32, rw - PANELS_DRAW_TWO_I32, PANELS_DRAW_ROW_HEIGHT, PANELS_COLOR_ROW_SELECT);
            editor_font_draw_string(pixels, fb_w, fb_h, NODES[i], rx + PANELS_DRAW_PAD_X, row_y, PANELS_COLOR_HEADER_TEXT, PANELS_DRAW_FONT_SCALE);
        } else {
            uint32_t color = (i < (size_t)PANELS_DRAW_TWO_I32) ? PANELS_COLOR_PREFAB_BLUE : PANELS_COLOR_TEXT_PRIMARY;
            editor_font_draw_string(pixels, fb_w, fb_h, NODES[i], rx + PANELS_DRAW_PAD_X, row_y, color, PANELS_DRAW_FONT_SCALE);
        }
    }
}

static void draw_inspector_asset(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t rx,
    int32_t ry)
{
    static const char *PLATS[PANELS_TOTAL_PLAT_ITEMS] = {
        PANELS_STR_PLAT_ANY,
        PANELS_STR_PLAT_EDITOR,
        PANELS_STR_PLAT_STANDALONE,
        PANELS_STR_PLAT_WEB,
        PANELS_STR_PLAT_IOS,
        PANELS_STR_PLAT_ANDROID,
        PANELS_STR_PLAT_WEBGL,
        PANELS_STR_PLAT_WS,
        PANELS_STR_PLAT_TIZEN
    };
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_INSP_ASSET_TITLE, rx, ry, PANELS_COLOR_TEXT_KEYWORD, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_INSP_OPEN_BTN, rx, ry, PANELS_COLOR_ACCENT_BLUE, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_PAD_Y;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_INSP_PLAT_TITLE, rx, ry, PANELS_COLOR_HEADER_TEXT, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    for (size_t i = PANELS_DRAW_ZERO_SZ; i < PANELS_TOTAL_PLAT_ITEMS; i += PANELS_DRAW_ONE_SZ) {
        editor_font_draw_string(pixels, fb_w, fb_h, PLATS[i], rx, ry, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
        ry += PANELS_DRAW_ROW_HEIGHT;
    }
    ry += PANELS_DRAW_PAD_Y;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_INSP_ACTIONS, rx, ry, PANELS_COLOR_ACCENT_BLUE, PANELS_DRAW_FONT_SCALE);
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
    draw_header(pixels, fb_w, fb_h, rect, PANELS_STR_INSPECTOR, PANELS_COLOR_ACCENT_BLUE);
    int32_t rx = (int32_t)rect->x + PANELS_DRAW_PAD_X;
    int32_t ry = (int32_t)rect->y + PANELS_DRAW_HEADER_HEIGHT + PANELS_DRAW_PAD_Y;

    if (selected_index == PANELS_ASSET_SPECIAL_ID) {
        draw_inspector_asset(pixels, fb_w, fb_h, rx, ry);
        return;
    }

    const char *title = (selected_index >= (uint32_t)PANELS_BASE_HIERARCHY_ITEMS) ? PANELS_STR_INSP_NEW_TITLE : PANELS_STR_INSP_ENT_TITLE;
    editor_font_draw_string(pixels, fb_w, fb_h, title, rx, ry, PANELS_COLOR_HEADER_TEXT, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_INSP_TAG_LAYER, rx, ry, PANELS_COLOR_TEXT_DIM, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_PAD_Y;

    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_SEC_TRANSFORM, rx, ry, PANELS_COLOR_TEXT_KEYWORD, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    const char *pos = (mode == EDITOR_MODE_3D) ? PANELS_STR_POS_3D : PANELS_STR_POS_2D;
    editor_font_draw_string(pixels, fb_w, fb_h, pos, rx, ry, PANELS_COLOR_TEXT_VALUE, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_ROT, rx, ry, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_SCALE, rx, ry, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_PAD_Y;

    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_SEC_CONTROLLER, rx, ry, PANELS_COLOR_TEXT_KEYWORD, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_CTRL_SPEED, rx, ry, PANELS_COLOR_TEXT_VALUE, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_PAD_Y;

    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_SEC_SCRIPT, rx, ry, PANELS_COLOR_TEXT_KEYWORD, PANELS_DRAW_FONT_SCALE);
    ry += PANELS_DRAW_ROW_HEIGHT + PANELS_DRAW_PAD_Y;
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_BTN_ADD_COMP, rx, ry, PANELS_COLOR_ACCENT_BLUE, PANELS_DRAW_FONT_SCALE);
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
    static const char *TREE[PANELS_TOTAL_TREE_ITEMS] = {
        PANELS_STR_TREE_ASSETS,
        PANELS_STR_TREE_ANIM,
        PANELS_STR_TREE_AUDIO,
        PANELS_STR_TREE_MATS,
        PANELS_STR_TREE_MODELS,
        PANELS_STR_TREE_PLUGINS,
        PANELS_STR_TREE_PREFABS,
        PANELS_STR_TREE_SCENES,
        PANELS_STR_TREE_SCRIPTS,
        PANELS_STR_TREE_TEX
    };
    static const char *GRID[PANELS_TOTAL_GRID_ITEMS] = {
        PANELS_STR_GRID_ROW1,
        PANELS_STR_GRID_ROW2,
        PANELS_STR_GRID_ROW3
    };
    draw_header(pixels, fb_w, fb_h, rect, PANELS_STR_ASSETS, PANELS_COLOR_TEXT_DIM);
    int32_t rx = (int32_t)rect->x;
    int32_t ry = (int32_t)rect->y + PANELS_DRAW_HEADER_HEIGHT;
    int32_t rh = (int32_t)rect->height - PANELS_DRAW_HEADER_HEIGHT;
    int32_t rw = (int32_t)rect->width;

    panels_fill_rect(pixels, fb_w, fb_h, rx, ry, PANELS_TREE_SPLIT_WIDTH, rh, PANELS_COLOR_TREE_BG);
    panels_fill_rect(pixels, fb_w, fb_h, rx + PANELS_TREE_SPLIT_WIDTH, ry, PANELS_DRAW_BORDER_THICK, rh, PANELS_COLOR_HEADER_BORDER);

    int32_t tree_y = ry + PANELS_DRAW_PAD_Y;
    for (size_t i = PANELS_DRAW_ZERO_SZ; i < PANELS_TOTAL_TREE_ITEMS; i += PANELS_DRAW_ONE_SZ) {
        if (i == (size_t)PANELS_DRAW_FIVE_I32) {
            panels_fill_rect(pixels, fb_w, fb_h, rx + PANELS_DRAW_ONE_I32, tree_y - PANELS_DRAW_ONE_I32, PANELS_TREE_SPLIT_WIDTH - PANELS_DRAW_TWO_I32, PANELS_DRAW_ROW_HEIGHT, PANELS_COLOR_TREE_SELECT);
            editor_font_draw_string(pixels, fb_w, fb_h, TREE[i], rx + PANELS_DRAW_PAD_X, tree_y, PANELS_COLOR_HEADER_TEXT, PANELS_DRAW_FONT_SCALE);
        } else {
            editor_font_draw_string(pixels, fb_w, fb_h, TREE[i], rx + PANELS_DRAW_PAD_X, tree_y, PANELS_COLOR_TEXT_PRIMARY, PANELS_DRAW_FONT_SCALE);
        }
        tree_y += PANELS_DRAW_ROW_HEIGHT;
    }

    int32_t grid_x = rx + PANELS_TREE_SPLIT_WIDTH + (PANELS_DRAW_PAD_X * PANELS_DRAW_TWO_I32);
    int32_t grid_y = ry + (PANELS_DRAW_PAD_Y * PANELS_DRAW_TWO_I32);
    for (size_t i = PANELS_DRAW_ZERO_SZ; i < PANELS_TOTAL_GRID_ITEMS; i += PANELS_DRAW_ONE_SZ) {
        editor_font_draw_string(pixels, fb_w, fb_h, GRID[i], grid_x, grid_y, PANELS_COLOR_HEADER_TEXT, PANELS_DRAW_FONT_SCALE);
        grid_y += PANELS_DRAW_ROW_HEIGHT + (PANELS_DRAW_PAD_Y * PANELS_DRAW_TWO_I32);
    }

    int32_t bot_y = ry + rh - PANELS_DRAW_ROW_HEIGHT - PANELS_DRAW_PAD_Y;
    panels_fill_rect(pixels, fb_w, fb_h, rx, bot_y - PANELS_DRAW_BORDER_THICK, rw, PANELS_DRAW_BORDER_THICK, PANELS_COLOR_HEADER_BORDER);
    editor_font_draw_string(pixels, fb_w, fb_h, PANELS_STR_PROJECT_STATUS, rx + PANELS_DRAW_PAD_X, bot_y, PANELS_COLOR_TEXT_DIM, PANELS_DRAW_FONT_SCALE);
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
