#include "editor/editor_menu_bar.h"
#include <string.h>
#include "editor/editor_font.h"

static const EditorMenuItemDesc MENU_DESCS[MENU_DESCS_TOTAL_COUNT] = {
    { MENU_IDX_FILE, (uint32_t)MENU_ACTION_FILE_NEW, MENU_ITEM_NEW_PROJ, MENU_KEY_CTRL_N },
    { MENU_IDX_FILE, (uint32_t)MENU_ACTION_FILE_OPEN, MENU_ITEM_OPEN_PROJ, MENU_KEY_CTRL_O },
    { MENU_IDX_FILE, (uint32_t)MENU_ACTION_FILE_SAVE, MENU_ITEM_SAVE_PROJ, MENU_KEY_CTRL_S },
    { MENU_IDX_FILE, (uint32_t)MENU_ACTION_FILE_BUILD, MENU_ITEM_BUILD_EXE, MENU_KEY_CTRL_B },
    { MENU_IDX_FILE, (uint32_t)MENU_ACTION_FILE_CLOSE, MENU_ITEM_CLOSE_PROJ, MENU_KEY_CTRL_W },
    { MENU_IDX_FILE, (uint32_t)MENU_ACTION_FILE_EXIT, MENU_ITEM_EXIT, MENU_KEY_ALT_F4 },
    { MENU_IDX_EDIT, (uint32_t)MENU_ACTION_EDIT_UNDO, MENU_ITEM_UNDO, MENU_KEY_CTRL_Z },
    { MENU_IDX_EDIT, (uint32_t)MENU_ACTION_EDIT_REDO, MENU_ITEM_REDO, MENU_KEY_CTRL_Y },
    { MENU_IDX_EDIT, (uint32_t)MENU_ACTION_EDIT_DELETE, MENU_ITEM_DELETE, MENU_KEY_DEL },
    { MENU_IDX_EDIT, (uint32_t)MENU_ACTION_EDIT_SELECT_ALL, MENU_ITEM_SELECT_ALL, MENU_KEY_CTRL_A },
    { MENU_IDX_ASSETS, (uint32_t)MENU_ACTION_ASSET_SCRIPT, MENU_ITEM_ASSET_SCRIPT, MENU_KEY_EMPTY },
    { MENU_IDX_ASSETS, (uint32_t)MENU_ACTION_ASSET_MAT, MENU_ITEM_ASSET_MAT, MENU_KEY_EMPTY },
    { MENU_IDX_ASSETS, (uint32_t)MENU_ACTION_ASSET_SCENE, MENU_ITEM_ASSET_SCENE, MENU_KEY_EMPTY },
    { MENU_IDX_ASSETS, (uint32_t)MENU_ACTION_ASSET_REFRESH, MENU_ITEM_ASSET_REFRESH, MENU_KEY_EMPTY },
    { MENU_IDX_ASSETS, (uint32_t)MENU_ACTION_ASSET_IMPORT, MENU_ITEM_ASSET_IMPORT, MENU_KEY_EMPTY },
    { MENU_IDX_GAMEOBJ, (uint32_t)MENU_ACTION_GAMEOBJ_EMPTY, MENU_ITEM_OBJ_EMPTY, MENU_KEY_EMPTY },
    { MENU_IDX_GAMEOBJ, (uint32_t)MENU_ACTION_GAMEOBJ_CUBE, MENU_ITEM_OBJ_CUBE, MENU_KEY_EMPTY },
    { MENU_IDX_GAMEOBJ, (uint32_t)MENU_ACTION_GAMEOBJ_SPHERE, MENU_ITEM_OBJ_SPHERE, MENU_KEY_EMPTY },
    { MENU_IDX_GAMEOBJ, (uint32_t)MENU_ACTION_GAMEOBJ_SPRITE, MENU_ITEM_OBJ_SPRITE, MENU_KEY_EMPTY },
    { MENU_IDX_GAMEOBJ, (uint32_t)MENU_ACTION_ENTITY_PLAYER, MENU_ITEM_ADD_PLAYER, MENU_KEY_EMPTY },
    { MENU_IDX_GAMEOBJ, (uint32_t)MENU_ACTION_ENTITY_LIGHT, MENU_ITEM_ADD_LIGHT, MENU_KEY_EMPTY },
    { MENU_IDX_COMP, (uint32_t)MENU_ACTION_COMP_TRANSFORM, MENU_ITEM_COMP_TRANSFORM, MENU_KEY_EMPTY },
    { MENU_IDX_COMP, (uint32_t)MENU_ACTION_COMP_RIGIDBODY, MENU_ITEM_COMP_RIGIDBODY, MENU_KEY_EMPTY },
    { MENU_IDX_COMP, (uint32_t)MENU_ACTION_COMP_COLLIDER, MENU_ITEM_COMP_COLLIDER, MENU_KEY_EMPTY },
    { MENU_IDX_COMP, (uint32_t)MENU_ACTION_COMP_RENDERER, MENU_ITEM_COMP_RENDERER, MENU_KEY_EMPTY },
    { MENU_IDX_COMP, (uint32_t)MENU_ACTION_COMP_CATALOG, MENU_ITEM_COMP_CATALOG, MENU_KEY_EMPTY },
    { MENU_IDX_WINDOW, (uint32_t)MENU_ACTION_WIN_LAYOUT_2X3, MENU_ITEM_WIN_LAYOUT_2X3, MENU_KEY_EMPTY },
    { MENU_IDX_WINDOW, (uint32_t)MENU_ACTION_WIN_LAYOUT_DEF, MENU_ITEM_WIN_LAYOUT_DEF, MENU_KEY_EMPTY },
    { MENU_IDX_WINDOW, (uint32_t)MENU_ACTION_WIN_LAYOUT_TALL, MENU_ITEM_WIN_LAYOUT_TALL, MENU_KEY_EMPTY },
    { MENU_IDX_WINDOW, (uint32_t)MENU_ACTION_WIN_LAYOUT_WIDE, MENU_ITEM_WIN_LAYOUT_WIDE, MENU_KEY_EMPTY },
    { MENU_IDX_WINDOW, (uint32_t)MENU_ACTION_VIEW_HIER, MENU_ITEM_VIEW_HIER, MENU_KEY_EMPTY },
    { MENU_IDX_WINDOW, (uint32_t)MENU_ACTION_VIEW_INSP, MENU_ITEM_VIEW_INSP, MENU_KEY_EMPTY }
};

static void fill_rect(
    uint32_t *pix,
    uint32_t w,
    uint32_t h,
    int32_t rx,
    int32_t ry,
    int32_t rw,
    int32_t rh,
    uint32_t col)
{
    int32_t x0 = (rx < MENU_INT_ZERO) ? MENU_INT_ZERO : rx;
    int32_t y0 = (ry < MENU_INT_ZERO) ? MENU_INT_ZERO : ry;
    int32_t x1 = (rx + rw > (int32_t)w) ? (int32_t)w : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)h) ? (int32_t)h : (ry + rh);
    for (int32_t py = y0; py < y1; ++py) {
        for (int32_t px = x0; px < x1; ++px) {
            pix[(size_t)py * (size_t)w + (size_t)px] = col;
        }
    }
}

EngineResult editor_menu_bar_init(EditorMenuBar *menu_bar)
{
    if (menu_bar == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(menu_bar, (int)EDITOR_MENU_ZERO_SZ, sizeof(EditorMenuBar));
    menu_bar->active_menu_index = EDITOR_MENU_NO_ACTIVE;
    menu_bar->menu_count = EDITOR_MENU_MAX_MENUS;

    static const char *TITLES[EDITOR_MENU_MAX_MENUS] = {
        MENU_TITLE_FILE, MENU_TITLE_EDIT, MENU_TITLE_ASSETS, MENU_TITLE_GAMEOBJ,
        MENU_TITLE_COMP, MENU_TITLE_WINDOW, MENU_TITLE_BUILD, MENU_TITLE_HELP
    };

    for (size_t i = EDITOR_MENU_ZERO_SZ; i < EDITOR_MENU_MAX_MENUS; ++i) {
        size_t tlen = strlen(TITLES[i]);
        if (tlen >= EDITOR_MENU_ITEM_NAME_MAX_LEN) {
            tlen = EDITOR_MENU_ITEM_NAME_MAX_LEN - EDITOR_MENU_ONE_SZ;
        }
        memcpy(menu_bar->menus[i].title, TITLES[i], tlen);
    }

    for (size_t i = EDITOR_MENU_ZERO_SZ; i < MENU_DESCS_TOTAL_COUNT; ++i) {
        const EditorMenuItemDesc *desc = &MENU_DESCS[i];
        EditorMenuDropdown *d = &menu_bar->menus[desc->menu_idx];
        if (d->item_count < EDITOR_MENU_MAX_ITEMS) {
            EditorMenuItem *it = &d->items[d->item_count];
            it->action_id = desc->action_id;
            it->is_enabled = true;
            size_t llen = strlen(desc->label);
            if (llen >= EDITOR_MENU_ITEM_NAME_MAX_LEN) {
                llen = EDITOR_MENU_ITEM_NAME_MAX_LEN - EDITOR_MENU_ONE_SZ;
            }
            size_t slen = strlen(desc->shortcut);
            if (slen >= EDITOR_MENU_SHORTCUT_MAX_LEN) {
                slen = EDITOR_MENU_SHORTCUT_MAX_LEN - EDITOR_MENU_ONE_SZ;
            }
            memcpy(it->label, desc->label, llen);
            memcpy(it->shortcut, desc->shortcut, slen);
            d->item_count += EDITOR_MENU_ONE_SZ;
        }
    }

    int32_t cur_x = MENU_BAR_START_X;
    for (size_t i = EDITOR_MENU_ZERO_SZ; i < menu_bar->menu_count; ++i) {
        menu_bar->menus[i].x_offset = cur_x;
        int32_t tw = editor_font_string_width(menu_bar->menus[i].title, MENU_FONT_SCALE);
        menu_bar->menus[i].width = tw + (MENU_BAR_ITEM_PAD_X * MENU_INT_TWO);
        cur_x += menu_bar->menus[i].width;
    }
    return ENGINE_RESULT_OK;
}

size_t editor_menu_bar_get_menu_count(const EditorMenuBar *menu_bar)
{
    return (menu_bar != NULL) ? menu_bar->menu_count : EDITOR_MENU_ZERO_SZ;
}

const EditorMenuDropdown *editor_menu_bar_get_menu(const EditorMenuBar *menu_bar, size_t menu_index)
{
    if (menu_bar == NULL || menu_index >= menu_bar->menu_count) {
        return NULL;
    }
    return &menu_bar->menus[menu_index];
}

EngineResult editor_menu_bar_toggle_menu(EditorMenuBar *menu_bar, size_t menu_index)
{
    if (menu_bar == NULL || menu_index >= menu_bar->menu_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    bool was_open = menu_bar->menus[menu_index].is_open;
    for (size_t i = EDITOR_MENU_ZERO_SZ; i < menu_bar->menu_count; ++i) {
        menu_bar->menus[i].is_open = false;
    }
    if (!was_open) {
        menu_bar->menus[menu_index].is_open = true;
        menu_bar->active_menu_index = (int32_t)menu_index;
    } else {
        menu_bar->active_menu_index = EDITOR_MENU_NO_ACTIVE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_menu_bar_close_all(EditorMenuBar *menu_bar)
{
    if (menu_bar == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = EDITOR_MENU_ZERO_SZ; i < menu_bar->menu_count; ++i) {
        menu_bar->menus[i].is_open = false;
    }
    menu_bar->active_menu_index = EDITOR_MENU_NO_ACTIVE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_menu_bar_trigger_action(
    EditorMenuBar *menu_bar,
    uint32_t action_id,
    uint32_t *out_triggered_action)
{
    if (menu_bar == NULL || out_triggered_action == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = editor_menu_bar_close_all(menu_bar);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    *out_triggered_action = action_id;
    return ENGINE_RESULT_OK;
}

EngineResult editor_menu_bar_hit_test_menu(
    const EditorMenuBar *menu_bar,
    float x,
    float y,
    size_t *out_menu_index)
{
    if (menu_bar == NULL || out_menu_index == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (y < MENU_F32_ZERO || y >= (float)MENU_BAR_HEIGHT_PX) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    for (size_t i = EDITOR_MENU_ZERO_SZ; i < menu_bar->menu_count; ++i) {
        float mx0 = (float)menu_bar->menus[i].x_offset;
        float mx1 = mx0 + (float)menu_bar->menus[i].width;
        if (x >= mx0 && x < mx1) {
            *out_menu_index = i;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult editor_menu_bar_hit_test_item(
    const EditorMenuBar *menu_bar,
    float x,
    float y,
    uint32_t *out_action_id)
{
    if (menu_bar == NULL || out_action_id == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (menu_bar->active_menu_index == EDITOR_MENU_NO_ACTIVE) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    const EditorMenuDropdown *d = &menu_bar->menus[(size_t)menu_bar->active_menu_index];
    float dx0 = (float)d->x_offset;
    float dx1 = dx0 + (float)MENU_DROPDOWN_WIDTH_PX;
    float dy0 = (float)MENU_BAR_HEIGHT_PX;
    float dy1 = dy0 + (float)(d->item_count * (size_t)MENU_ITEM_HEIGHT_PX) + (float)(MENU_DROPDOWN_PAD_Y * MENU_INT_TWO);
    if (x < dx0 || x >= dx1 || y < dy0 || y >= dy1) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    float rel_y = y - dy0 - (float)MENU_DROPDOWN_PAD_Y;
    if (rel_y < MENU_F32_ZERO) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    size_t item_idx = (size_t)(rel_y / (float)MENU_ITEM_HEIGHT_PX);
    if (item_idx >= d->item_count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_action_id = d->items[item_idx].action_id;
    return ENGINE_RESULT_OK;
}

static void render_dropdown(
    const EditorMenuDropdown *d,
    uint32_t *pix,
    uint32_t fb_w,
    uint32_t fb_h,
    float mx,
    float my)
{
    int32_t dx = d->x_offset;
    int32_t dy = MENU_BAR_HEIGHT_PX;
    int32_t dw = MENU_DROPDOWN_WIDTH_PX;
    int32_t dh = ((int32_t)d->item_count * MENU_ITEM_HEIGHT_PX) + (MENU_DROPDOWN_PAD_Y * MENU_INT_TWO);

    fill_rect(pix, fb_w, fb_h, dx, dy, dw, dh, MENU_COLOR_DROPDOWN_BG);
    fill_rect(pix, fb_w, fb_h, dx, dy, dw, MENU_INT_ONE, MENU_COLOR_DROPDOWN_BORDER);
    fill_rect(pix, fb_w, fb_h, dx, dy + dh - MENU_INT_ONE, dw, MENU_INT_ONE, MENU_COLOR_DROPDOWN_BORDER);
    fill_rect(pix, fb_w, fb_h, dx, dy, MENU_INT_ONE, dh, MENU_COLOR_DROPDOWN_BORDER);
    fill_rect(pix, fb_w, fb_h, dx + dw - MENU_INT_ONE, dy, MENU_INT_ONE, dh, MENU_COLOR_DROPDOWN_BORDER);

    for (size_t i = EDITOR_MENU_ZERO_SZ; i < d->item_count; ++i) {
        int32_t iy = dy + MENU_DROPDOWN_PAD_Y + ((int32_t)i * MENU_ITEM_HEIGHT_PX);
        bool hover = (mx >= (float)dx && mx < (float)(dx + dw) &&
                      my >= (float)iy && my < (float)(iy + MENU_ITEM_HEIGHT_PX));
        if (hover) {
            fill_rect(pix, fb_w, fb_h, dx + MENU_INT_TWO, iy, dw - MENU_INT_FOUR, MENU_ITEM_HEIGHT_PX, MENU_COLOR_SELECT_BG);
        }
        uint32_t tc = hover ? MENU_COLOR_TEXT_HOVER : MENU_COLOR_TEXT_NORMAL;
        editor_font_draw_string(pix, fb_w, fb_h, d->items[i].label, dx + MENU_INT_EIGHT, iy + MENU_INT_FOUR, tc, MENU_FONT_SCALE);
        if (d->items[i].shortcut[EDITOR_MENU_ZERO_SZ] != MENU_CHAR_NULL) {
            int32_t sw = editor_font_string_width(d->items[i].shortcut, MENU_FONT_SCALE);
            editor_font_draw_string(pix, fb_w, fb_h, d->items[i].shortcut, dx + dw - sw - MENU_INT_EIGHT, iy + MENU_INT_FOUR, MENU_COLOR_TEXT_SHORTCUT, MENU_FONT_SCALE);
        }
    }
}

EngineResult editor_menu_bar_render(
    const EditorMenuBar *menu_bar,
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    float mouse_x,
    float mouse_y)
{
    if (menu_bar == NULL || pixels == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    fill_rect(pixels, fb_w, fb_h, MENU_INT_ZERO, MENU_INT_ZERO, (int32_t)fb_w, MENU_BAR_HEIGHT_PX, MENU_COLOR_BAR_BG);
    editor_font_draw_string(pixels, fb_w, fb_h, MENU_STR_UNITY, MENU_INT_EIGHT, MENU_INT_FOUR - MENU_INT_ONE, MENU_COLOR_TEXT_HOVER, MENU_FONT_SCALE);

    for (size_t i = EDITOR_MENU_ZERO_SZ; i < menu_bar->menu_count; ++i) {
        const EditorMenuDropdown *d = &menu_bar->menus[i];
        bool is_hover = (mouse_x >= (float)d->x_offset && mouse_x < (float)(d->x_offset + d->width) &&
                         mouse_y >= MENU_F32_ZERO && mouse_y < (float)MENU_BAR_HEIGHT_PX);
        if (d->is_open) {
            fill_rect(pixels, fb_w, fb_h, d->x_offset, MENU_INT_ZERO, d->width, MENU_BAR_HEIGHT_PX, MENU_COLOR_SELECT_BG);
        } else if (is_hover) {
            fill_rect(pixels, fb_w, fb_h, d->x_offset, MENU_INT_ZERO, d->width, MENU_BAR_HEIGHT_PX, MENU_COLOR_ITEM_HOVER);
        }
        uint32_t col = (d->is_open || is_hover) ? MENU_COLOR_TEXT_HOVER : MENU_COLOR_TEXT_NORMAL;
        editor_font_draw_string(pixels, fb_w, fb_h, d->title, d->x_offset + MENU_BAR_ITEM_PAD_X, MENU_INT_FOUR - MENU_INT_ONE, col, MENU_FONT_SCALE);
    }
    if (menu_bar->active_menu_index != EDITOR_MENU_NO_ACTIVE) {
        render_dropdown(&menu_bar->menus[(size_t)menu_bar->active_menu_index], pixels, fb_w, fb_h, mouse_x, mouse_y);
    }
    return ENGINE_RESULT_OK;
}
