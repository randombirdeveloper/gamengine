#include "game/dungeon_menu.h"
#include "game/dungeon_font.h"
#include "memory/memory_defs.h"
#include "platform/platform_defs.h"

struct DungeonMenu {
    Allocator *allocator;
    uint32_t current_screen;
    uint32_t selected_index;
    bool is_open;
    bool quit_requested;
    bool restart_requested;
    bool scanlines_enabled;
    bool glow_boost;
    bool brightness_high;
};

static void menu_fill_box(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t color)
{
    int32_t x0 = (rx < DUNGEON_MENU_I0) ? DUNGEON_MENU_I0 : rx;
    int32_t y0 = (ry < DUNGEON_MENU_I0) ? DUNGEON_MENU_I0 : ry;
    int32_t x1 = (rx + rw > (int32_t)fb_w) ? (int32_t)fb_w : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)fb_h) ? (int32_t)fb_h : (ry + rh);
    for (int32_t py = y0; py < y1; py += DUNGEON_MENU_I1) {
        size_t row = (size_t)py * (size_t)fb_w;
        for (int32_t px = x0; px < x1; px += DUNGEON_MENU_I1) {
            pixels[row + (size_t)px] = color;
        }
    }
}

static void menu_stroke_box(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t color)
{
    menu_fill_box(pixels, fb_w, fb_h, rx, ry, rw, DUNGEON_MENU_BORDER_THICK, color);
    menu_fill_box(pixels, fb_w, fb_h, rx, ry + rh - DUNGEON_MENU_BORDER_THICK, rw, DUNGEON_MENU_BORDER_THICK, color);
    menu_fill_box(pixels, fb_w, fb_h, rx, ry, DUNGEON_MENU_BORDER_THICK, rh, color);
    menu_fill_box(pixels, fb_w, fb_h, rx + rw - DUNGEON_MENU_BORDER_THICK, ry, DUNGEON_MENU_BORDER_THICK, rh, color);
}

EngineResult dungeon_menu_create(Allocator *allocator, DungeonMenu **out_menu)
{
    if (allocator == NULL || out_menu == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_menu = NULL;
    DungeonMenu *m = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(DungeonMenu), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&m);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    m->allocator = allocator;
    m->current_screen = DUNGEON_MENU_SCREEN_MAIN;
    m->selected_index = DUNGEON_MENU_MAIN_RESUME;
    m->is_open = false;
    m->scanlines_enabled = false;
    *out_menu = m;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_menu_destroy(DungeonMenu *menu)
{
    if (menu == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return allocator_free(menu->allocator, menu, sizeof(DungeonMenu));
}

void dungeon_menu_toggle(DungeonMenu *menu)
{
    if (menu != NULL) {
        menu->is_open = !menu->is_open;
        menu->current_screen = DUNGEON_MENU_SCREEN_MAIN;
        menu->selected_index = DUNGEON_MENU_MAIN_RESUME;
    }
}

void dungeon_menu_open(DungeonMenu *menu)
{
    if (menu != NULL) {
        menu->is_open = true;
        menu->current_screen = DUNGEON_MENU_SCREEN_MAIN;
        menu->selected_index = DUNGEON_MENU_MAIN_RESUME;
    }
}

void dungeon_menu_close(DungeonMenu *menu)
{
    if (menu != NULL) {
        menu->is_open = false;
    }
}

bool dungeon_menu_is_open(const DungeonMenu *menu) { return (menu != NULL) && menu->is_open; }
bool dungeon_menu_is_quit_requested(const DungeonMenu *menu) { return (menu != NULL) && menu->quit_requested; }
void dungeon_menu_clear_quit_requested(DungeonMenu *menu) { if (menu != NULL) { menu->quit_requested = false; } }
bool dungeon_menu_is_restart_requested(const DungeonMenu *menu) { return (menu != NULL) && menu->restart_requested; }
void dungeon_menu_clear_restart_requested(DungeonMenu *menu) { if (menu != NULL) { menu->restart_requested = false; } }
bool dungeon_menu_is_scanlines_enabled(const DungeonMenu *menu) { return (menu != NULL) && menu->scanlines_enabled; }
bool dungeon_menu_is_glow_boost_enabled(const DungeonMenu *menu) { return (menu != NULL) && menu->glow_boost; }
bool dungeon_menu_is_brightness_high(const DungeonMenu *menu) { return (menu != NULL) && menu->brightness_high; }

static void handle_select_action(DungeonMenu *menu)
{
    if (menu->current_screen == DUNGEON_MENU_SCREEN_MAIN) {
        if (menu->selected_index == DUNGEON_MENU_MAIN_RESUME) {
            menu->is_open = false;
        } else if (menu->selected_index == DUNGEON_MENU_MAIN_CONTROLS) {
            menu->current_screen = DUNGEON_MENU_SCREEN_CONTROLS;
            menu->selected_index = DUNGEON_MENU_CTRL_BACK;
        } else if (menu->selected_index == DUNGEON_MENU_MAIN_GRAPHICS) {
            menu->current_screen = DUNGEON_MENU_SCREEN_GRAPHICS;
            menu->selected_index = DUNGEON_MENU_GFX_SCANLINES;
        } else if (menu->selected_index == DUNGEON_MENU_MAIN_RESTART) {
            menu->restart_requested = true;
            menu->is_open = false;
        } else if (menu->selected_index == DUNGEON_MENU_MAIN_QUIT) {
            menu->quit_requested = true;
            menu->is_open = false;
        }
    } else if (menu->current_screen == DUNGEON_MENU_SCREEN_GRAPHICS) {
        if (menu->selected_index == DUNGEON_MENU_GFX_SCANLINES) {
            menu->scanlines_enabled = !menu->scanlines_enabled;
        } else if (menu->selected_index == DUNGEON_MENU_GFX_GLOW) {
            menu->glow_boost = !menu->glow_boost;
        } else if (menu->selected_index == DUNGEON_MENU_GFX_BRIGHTNESS) {
            menu->brightness_high = !menu->brightness_high;
        } else if (menu->selected_index == DUNGEON_MENU_GFX_BACK) {
            menu->current_screen = DUNGEON_MENU_SCREEN_MAIN;
            menu->selected_index = DUNGEON_MENU_MAIN_GRAPHICS;
        }
    } else if (menu->current_screen == DUNGEON_MENU_SCREEN_CONTROLS) {
        menu->current_screen = DUNGEON_MENU_SCREEN_MAIN;
        menu->selected_index = DUNGEON_MENU_MAIN_CONTROLS;
    }
}

void dungeon_menu_handle_key_down(DungeonMenu *menu, uint32_t scancode)
{
    if (menu == NULL) {
        return;
    }
    if (scancode == (uint32_t)PLATFORM_SCANCODE_ESCAPE) {
        if (menu->current_screen != DUNGEON_MENU_SCREEN_MAIN) {
            menu->current_screen = DUNGEON_MENU_SCREEN_MAIN;
            menu->selected_index = DUNGEON_MENU_MAIN_RESUME;
        } else {
            menu->is_open = !menu->is_open;
        }
        return;
    }
    if (!menu->is_open) {
        return;
    }
    uint32_t count = (menu->current_screen == DUNGEON_MENU_SCREEN_MAIN) ? DUNGEON_MENU_MAIN_COUNT :
                     (menu->current_screen == DUNGEON_MENU_SCREEN_GRAPHICS) ? DUNGEON_MENU_GFX_COUNT : DUNGEON_MENU_CTRL_COUNT;

    if (scancode == (uint32_t)PLATFORM_SCANCODE_W || scancode == (uint32_t)PLATFORM_SCANCODE_UP) {
        menu->selected_index = (menu->selected_index == DUNGEON_MENU_U0) ? (count - DUNGEON_MENU_U1) : (menu->selected_index - DUNGEON_MENU_U1);
    } else if (scancode == (uint32_t)PLATFORM_SCANCODE_S || scancode == (uint32_t)PLATFORM_SCANCODE_DOWN) {
        menu->selected_index = (menu->selected_index + DUNGEON_MENU_U1) % count;
    } else if (scancode == (uint32_t)PLATFORM_SCANCODE_RETURN || scancode == (uint32_t)PLATFORM_SCANCODE_SPACE || scancode == (uint32_t)PLATFORM_SCANCODE_E) {
        handle_select_action(menu);
    }
}

static void render_main_screen(const DungeonMenu *menu, uint32_t *pixels, uint32_t width, uint32_t height, int32_t px, int32_t py)
{
    static const char *labels[] = {
        DUNGEON_MENU_STR_RESUME, DUNGEON_MENU_STR_CONTROLS, DUNGEON_MENU_STR_GRAPHICS,
        DUNGEON_MENU_STR_RESTART, DUNGEON_MENU_STR_QUIT
    };
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_TITLE, px + DUNGEON_MENU_I40, py + DUNGEON_MENU_I20, DUNGEON_MENU_COLOR_TITLE, (int32_t)DUNGEON_MENU_FONT_SCALE_TITLE);
    for (uint32_t i = DUNGEON_MENU_U0; i < DUNGEON_MENU_MAIN_COUNT; i += DUNGEON_MENU_U1) {
        int32_t iy = py + DUNGEON_MENU_I60 + ((int32_t)i * DUNGEON_MENU_I32);
        bool sel = (i == menu->selected_index);
        uint32_t col = sel ? DUNGEON_MENU_COLOR_SELECT : DUNGEON_MENU_COLOR_TEXT;
        if (sel) {
            dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_CURSOR, px + DUNGEON_MENU_I40, iy, DUNGEON_MENU_COLOR_CURSOR, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
        }
        dungeon_font_draw_string(pixels, width, height, labels[i], px + DUNGEON_MENU_I60, iy, col, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
    }
}

static void render_controls_screen(const DungeonMenu *menu, uint32_t *pixels, uint32_t width, uint32_t height, int32_t px, int32_t py)
{
    (void)menu;
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_TITLE_CTRL, px + DUNGEON_MENU_I40, py + DUNGEON_MENU_I16, DUNGEON_MENU_COLOR_TITLE, (int32_t)DUNGEON_MENU_FONT_SCALE_TITLE);
    int32_t cy = py + DUNGEON_MENU_I40;
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_CTRL_MOVE, px + DUNGEON_MENU_I20, cy + DUNGEON_MENU_I16, DUNGEON_MENU_COLOR_TEXT, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_CTRL_ATK, px + DUNGEON_MENU_I20, cy + DUNGEON_MENU_I32, DUNGEON_MENU_COLOR_TEXT, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_CTRL_UPG, px + DUNGEON_MENU_I20, cy + ((int32_t)DUNGEON_MENU_I24 * DUNGEON_MENU_I2), DUNGEON_MENU_COLOR_TEXT, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_CTRL_ENC, px + DUNGEON_MENU_I20, cy + DUNGEON_MENU_I60 + DUNGEON_MENU_I4, DUNGEON_MENU_COLOR_TEXT, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_CTRL_ESC, px + DUNGEON_MENU_I20, cy + DUNGEON_MENU_I60 + DUNGEON_MENU_I20, DUNGEON_MENU_COLOR_DIM, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
    int32_t by = py + DUNGEON_MENU_PANEL_H - DUNGEON_MENU_I32;
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_CURSOR, px + DUNGEON_MENU_I40, by, DUNGEON_MENU_COLOR_CURSOR, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_BACK, px + DUNGEON_MENU_I60, by, DUNGEON_MENU_COLOR_SELECT, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
}

static void render_graphics_screen(const DungeonMenu *menu, uint32_t *pixels, uint32_t width, uint32_t height, int32_t px, int32_t py)
{
    dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_TITLE_GFX, px + DUNGEON_MENU_I20, py + DUNGEON_MENU_I16, DUNGEON_MENU_COLOR_TITLE, (int32_t)DUNGEON_MENU_FONT_SCALE_TITLE);
    static const char *labels[] = {
        DUNGEON_MENU_STR_GFX_SCAN, DUNGEON_MENU_STR_GFX_GLOW, DUNGEON_MENU_STR_GFX_BRT, DUNGEON_MENU_STR_BACK
    };
    for (uint32_t i = DUNGEON_MENU_U0; i < DUNGEON_MENU_GFX_COUNT; i += DUNGEON_MENU_U1) {
        int32_t iy = py + DUNGEON_MENU_I60 + ((int32_t)i * DUNGEON_MENU_I32);
        bool sel = (i == menu->selected_index);
        uint32_t col = sel ? DUNGEON_MENU_COLOR_SELECT : DUNGEON_MENU_COLOR_TEXT;
        if (sel) {
            dungeon_font_draw_string(pixels, width, height, DUNGEON_MENU_STR_CURSOR, px + DUNGEON_MENU_I20, iy, DUNGEON_MENU_COLOR_CURSOR, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
        }
        dungeon_font_draw_string(pixels, width, height, labels[i], px + DUNGEON_MENU_I40, iy, col, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
        const char *v = (i == DUNGEON_MENU_GFX_SCANLINES) ? (menu->scanlines_enabled ? DUNGEON_MENU_STR_ON : DUNGEON_MENU_STR_OFF) :
                        (i == DUNGEON_MENU_GFX_GLOW) ? (menu->glow_boost ? DUNGEON_MENU_STR_HIGH : DUNGEON_MENU_STR_NORM) :
                        (i == DUNGEON_MENU_GFX_BRIGHTNESS) ? (menu->brightness_high ? DUNGEON_MENU_STR_HIGH : DUNGEON_MENU_STR_NORM) : NULL;
        if (v != NULL) {
            dungeon_font_draw_string(pixels, width, height, v, px + DUNGEON_MENU_I40 + DUNGEON_MENU_I100 + DUNGEON_MENU_I100, iy, col, (int32_t)DUNGEON_MENU_FONT_SCALE_ITEM);
        }
    }
}

void dungeon_menu_render(const DungeonMenu *menu, uint32_t *pixels, uint32_t width, uint32_t height)
{
    if (menu == NULL || !menu->is_open || pixels == NULL || width == DUNGEON_MENU_U0 || height == DUNGEON_MENU_U0) {
        return;
    }
    int32_t px = ((int32_t)width - DUNGEON_MENU_PANEL_W) / DUNGEON_MENU_I2;
    int32_t py = ((int32_t)height - DUNGEON_MENU_PANEL_H) / DUNGEON_MENU_I2;

    menu_fill_box(pixels, width, height, px, py, DUNGEON_MENU_PANEL_W, DUNGEON_MENU_PANEL_H, DUNGEON_MENU_COLOR_BG);
    menu_stroke_box(pixels, width, height, px, py, DUNGEON_MENU_PANEL_W, DUNGEON_MENU_PANEL_H, DUNGEON_MENU_COLOR_BORDER);

    if (menu->current_screen == DUNGEON_MENU_SCREEN_MAIN) {
        render_main_screen(menu, pixels, width, height, px, py);
    } else if (menu->current_screen == DUNGEON_MENU_SCREEN_CONTROLS) {
        render_controls_screen(menu, pixels, width, height, px, py);
    } else if (menu->current_screen == DUNGEON_MENU_SCREEN_GRAPHICS) {
        render_graphics_screen(menu, pixels, width, height, px, py);
    }
}

void dungeon_menu_apply_crt(const DungeonMenu *menu, uint32_t *pixels, uint32_t width, uint32_t height)
{
    if (menu == NULL || !menu->scanlines_enabled || pixels == NULL || width == DUNGEON_MENU_U0 || height == DUNGEON_MENU_U0) {
        return;
    }
    for (uint32_t r = DUNGEON_MENU_U1; r < height; r += DUNGEON_MENU_U2) {
        size_t row_start = (size_t)r * (size_t)width;
        for (uint32_t c = DUNGEON_MENU_U0; c < width; c += DUNGEON_MENU_U1) {
            uint32_t px_val = pixels[row_start + (size_t)c];
            pixels[row_start + (size_t)c] = (px_val & DUNGEON_MENU_CRT_MASK_R) >> DUNGEON_MENU_CRT_SHIFT;
        }
    }
}
