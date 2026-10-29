#include "game/dungeon_view.h"
#include <math.h>
#include <string.h>
#include "game/dungeon_tile.h"
#include "memory/memory_defs.h"

struct DungeonView {
    Allocator *allocator;
    uint32_t *pixels;
    uint32_t width;
    uint32_t height;
    float elapsed_time;
};

static void view_set_pixel(DungeonView *v, int32_t x, int32_t y, uint32_t color)
{
    if (x >= (int32_t)DUNGEON_U32_ZERO && x < (int32_t)v->width &&
        y >= (int32_t)DUNGEON_U32_ZERO && y < (int32_t)v->height) {
        v->pixels[((size_t)y * (size_t)v->width) + (size_t)x] = color;
    }
}

static void view_fill_rect(DungeonView *v, int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t color)
{
    int32_t x0 = (rx < (int32_t)DUNGEON_U32_ZERO) ? (int32_t)DUNGEON_U32_ZERO : rx;
    int32_t y0 = (ry < (int32_t)DUNGEON_U32_ZERO) ? (int32_t)DUNGEON_U32_ZERO : ry;
    int32_t x1 = rx + rw;
    int32_t y1 = ry + rh;
    if (x1 > (int32_t)v->width) {
        x1 = (int32_t)v->width;
    }
    if (y1 > (int32_t)v->height) {
        y1 = (int32_t)v->height;
    }
    for (int32_t py = y0; py < y1; py += (int32_t)DUNGEON_U32_ONE) {
        size_t row_start = (size_t)py * (size_t)v->width;
        for (int32_t px = x0; px < x1; px += (int32_t)DUNGEON_U32_ONE) {
            v->pixels[row_start + (size_t)px] = color;
        }
    }
}

static void view_stroke_rect(DungeonView *v, int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t color)
{
    view_fill_rect(v, rx, ry, rw, (int32_t)DUNGEON_U32_ONE, color);
    view_fill_rect(v, rx, ry + rh - (int32_t)DUNGEON_U32_ONE, rw, (int32_t)DUNGEON_U32_ONE, color);
    view_fill_rect(v, rx, ry, (int32_t)DUNGEON_U32_ONE, rh, color);
    view_fill_rect(v, rx + rw - (int32_t)DUNGEON_U32_ONE, ry, (int32_t)DUNGEON_U32_ONE, rh, color);
}

static void view_draw_brick_tile(DungeonView *v, int32_t sx, int32_t sy, int32_t sz)
{
    view_fill_rect(v, sx, sy, sz, sz, DUNGEON_HEX_BRICK_MAIN);
    view_fill_rect(v, sx, sy, sz, (int32_t)DUNGEON_U32_ONE, DUNGEON_HEX_BRICK_HIGHLIGHT);
    view_fill_rect(v, sx, sy, (int32_t)DUNGEON_U32_ONE, sz, DUNGEON_HEX_BRICK_HIGHLIGHT);
    view_fill_rect(v, sx, sy + sz - (int32_t)DUNGEON_U32_ONE, sz, (int32_t)DUNGEON_U32_ONE, DUNGEON_HEX_BRICK_SHADOW);
    view_fill_rect(v, sx + sz - (int32_t)DUNGEON_U32_ONE, sy, (int32_t)DUNGEON_U32_ONE, sz, DUNGEON_HEX_BRICK_SHADOW);
    view_fill_rect(v, sx, sy + (sz / (int32_t)DUNGEON_U32_TWO), sz, (int32_t)DUNGEON_U32_ONE, DUNGEON_HEX_BRICK_MORTAR);
}

static uint32_t view_get_enchant_hex(uint32_t enchant)
{
    static const uint32_t hex_map[] = {
        DUNGEON_HEX_ENCHANT_NONE, DUNGEON_HEX_ENCHANT_FIRE, DUNGEON_HEX_ENCHANT_ICE,
        DUNGEON_HEX_ENCHANT_LIGHTNING, DUNGEON_HEX_ENCHANT_POISON, DUNGEON_HEX_ENCHANT_VOID
    };
    return (enchant < (sizeof(hex_map) / sizeof(hex_map[DUNGEON_U32_ZERO]))) ? hex_map[enchant] : DUNGEON_HEX_ENCHANT_NONE;
}

static void view_render_tiles(DungeonView *v, const DungeonGame *game, float cam_x, float cam_y)
{
    for (uint32_t row = DUNGEON_U32_ZERO; row < DUNGEON_GRID_HEIGHT; row += DUNGEON_U32_ONE) {
        for (uint32_t col = DUNGEON_U32_ZERO; col < DUNGEON_GRID_WIDTH; col += DUNGEON_U32_ONE) {
            uint32_t tile_type = DUNGEON_TILE_EMPTY;
            if (dungeon_matrix_get(&game->matrix, col, row, &tile_type) != ENGINE_RESULT_OK) {
                continue;
            }
            float wx = DUNGEON_F32_ZERO;
            float wy = DUNGEON_F32_ZERO;
            engine_result_ignore(dungeon_matrix_tile_to_world(col, row, &wx, &wy));
            int32_t sx = (int32_t)(wx - cam_x) - DUNGEON_VIEW_HALF_TILE;
            int32_t sy = (int32_t)(wy - cam_y) - DUNGEON_VIEW_HALF_TILE;
            if (sx < -DUNGEON_VIEW_TILE_SIZE || sx >= (int32_t)v->width ||
                sy < -DUNGEON_VIEW_TILE_SIZE || sy >= (int32_t)v->height) {
                continue;
            }
            if (tile_type == DUNGEON_TILE_WALL) {
                view_draw_brick_tile(v, sx, sy, DUNGEON_VIEW_TILE_SIZE);
            } else if (tile_type == DUNGEON_TILE_FLOOR) {
                view_fill_rect(v, sx, sy, DUNGEON_VIEW_TILE_SIZE, DUNGEON_VIEW_TILE_SIZE, ((col + row) % DUNGEON_U32_TWO == DUNGEON_U32_ZERO) ? DUNGEON_HEX_FLOOR : DUNGEON_HEX_FLOOR_ALT);
            } else if (tile_type == DUNGEON_TILE_CHEST) {
                view_fill_rect(v, sx, sy, DUNGEON_VIEW_TILE_SIZE, DUNGEON_VIEW_TILE_SIZE, DUNGEON_HEX_FLOOR);
                view_fill_rect(v, sx + (int32_t)DUNGEON_U32_FOUR, sy + (int32_t)DUNGEON_U32_FOUR, DUNGEON_VIEW_TILE_SIZE - (int32_t)DUNGEON_U32_EIGHT, DUNGEON_VIEW_TILE_SIZE - (int32_t)DUNGEON_U32_EIGHT, DUNGEON_HEX_CHEST);
                view_fill_rect(v, sx + (int32_t)DUNGEON_U32_EIGHT, sy + (int32_t)DUNGEON_U32_EIGHT, (int32_t)DUNGEON_U32_EIGHT, (int32_t)DUNGEON_U32_FOUR, DUNGEON_HEX_CHEST_GOLD);
            } else if (tile_type == DUNGEON_TILE_DOOR) {
                view_fill_rect(v, sx, sy, DUNGEON_VIEW_TILE_SIZE, DUNGEON_VIEW_TILE_SIZE, DUNGEON_HEX_DOOR);
            } else if (tile_type == DUNGEON_TILE_SPAWN) {
                view_fill_rect(v, sx, sy, DUNGEON_VIEW_TILE_SIZE, DUNGEON_VIEW_TILE_SIZE, DUNGEON_HEX_SPAWN);
            } else if (tile_type == DUNGEON_TILE_BOSS_ROOM) {
                view_fill_rect(v, sx, sy, DUNGEON_VIEW_TILE_SIZE, DUNGEON_VIEW_TILE_SIZE, DUNGEON_HEX_BOSS_ROOM);
            } else if (tile_type == DUNGEON_TILE_EXIT) {
                view_fill_rect(v, sx, sy, DUNGEON_VIEW_TILE_SIZE, DUNGEON_VIEW_TILE_SIZE, DUNGEON_HEX_EXIT);
            }
        }
    }
}

static void view_render_weapon_glow(DungeonView *v, int32_t px, int32_t py, const DungeonWeapon *w, uint32_t facing_dir, float pulse)
{
    uint32_t glow_hex = view_get_enchant_hex(w->enchantment);
    int32_t blade_len = DUNGEON_VIEW_WEAPON_SIZE_BASE + ((int32_t)w->tier * DUNGEON_VIEW_WEAPON_SIZE_STEP);
    int32_t aura_ext = (int32_t)(pulse * (float)DUNGEON_VIEW_PULSE_MAX);
    int32_t wx = px;
    int32_t wy = py;
    if (facing_dir == DUNGEON_DIR_NORTH) {
        wy -= blade_len;
    } else if (facing_dir == DUNGEON_DIR_SOUTH) {
        wy += blade_len;
    } else if (facing_dir == DUNGEON_DIR_WEST) {
        wx -= blade_len;
    } else {
        wx += blade_len;
    }
    view_fill_rect(v, wx - aura_ext, wy - aura_ext, aura_ext * (int32_t)DUNGEON_U32_TWO, aura_ext * (int32_t)DUNGEON_U32_TWO, glow_hex);
    view_fill_rect(v, wx - (int32_t)DUNGEON_U32_TWO, wy - (int32_t)DUNGEON_U32_TWO, (int32_t)DUNGEON_U32_FOUR, (int32_t)DUNGEON_U32_FOUR, DUNGEON_HEX_WHITE);
}

static void view_render_entities(DungeonView *v, const DungeonGame *game, float cam_x, float cam_y, float pulse)
{
    for (uint32_t idx = DUNGEON_U32_ZERO; idx < game->enemies.enemy_count; idx += DUNGEON_U32_ONE) {
        const DungeonEnemy *e = &game->enemies.enemies[idx];
        if (!e->is_alive) {
            continue;
        }
        int32_t ex = (int32_t)(e->position.x - cam_x);
        int32_t ey = (int32_t)(e->position.y - cam_y);
        uint32_t ecol = (e->type == DUNGEON_ENEMY_TYPE_BOSS) ? DUNGEON_HEX_BOSS :
                        (e->type == DUNGEON_ENEMY_TYPE_ORC) ? DUNGEON_HEX_ORC :
                        (e->type == DUNGEON_ENEMY_TYPE_GOBLIN) ? DUNGEON_HEX_GOBLIN : DUNGEON_HEX_SKELETON;
        int32_t esz = (e->type == DUNGEON_ENEMY_TYPE_BOSS) ? DUNGEON_VIEW_BOSS_RENDER_SIZE : DUNGEON_VIEW_ENEMY_RENDER_SIZE;
        view_fill_rect(v, ex - (esz / (int32_t)DUNGEON_U32_TWO), ey - (esz / (int32_t)DUNGEON_U32_TWO), esz, esz, ecol);
        view_set_pixel(v, ex - (int32_t)DUNGEON_U32_TWO, ey - (int32_t)DUNGEON_U32_TWO, DUNGEON_HEX_ENEMY_EYE);
        view_set_pixel(v, ex + (int32_t)DUNGEON_U32_TWO, ey - (int32_t)DUNGEON_U32_TWO, DUNGEON_HEX_ENEMY_EYE);
        int32_t bar_w = DUNGEON_VIEW_OVERHEAD_HP_W;
        int32_t fill_w = (int32_t)((e->health / e->max_health) * (float)bar_w);
        view_fill_rect(v, ex - (bar_w / (int32_t)DUNGEON_U32_TWO), ey - (esz / (int32_t)DUNGEON_U32_TWO) - DUNGEON_VIEW_OVERHEAD_HP_OFFSET_Y, bar_w, DUNGEON_VIEW_OVERHEAD_HP_H, DUNGEON_HEX_HP_RED);
        view_fill_rect(v, ex - (bar_w / (int32_t)DUNGEON_U32_TWO), ey - (esz / (int32_t)DUNGEON_U32_TWO) - DUNGEON_VIEW_OVERHEAD_HP_OFFSET_Y, fill_w, DUNGEON_VIEW_OVERHEAD_HP_H, DUNGEON_HEX_HP_GREEN);
    }
    int32_t px = (int32_t)(game->player.position.x - cam_x);
    int32_t py = (int32_t)(game->player.position.y - cam_y);
    int32_t psz = DUNGEON_VIEW_PLAYER_RENDER_SIZE;
    view_fill_rect(v, px - (psz / (int32_t)DUNGEON_U32_TWO), py - (psz / (int32_t)DUNGEON_U32_TWO), psz, psz, DUNGEON_HEX_PLAYER);
    view_set_pixel(v, px - (int32_t)DUNGEON_U32_TWO, py - (int32_t)DUNGEON_U32_TWO, DUNGEON_HEX_PLAYER_EYE);
    view_set_pixel(v, px + (int32_t)DUNGEON_U32_TWO, py - (int32_t)DUNGEON_U32_TWO, DUNGEON_HEX_PLAYER_EYE);
    view_render_weapon_glow(v, px, py, &game->inventory.weapon, game->player.facing_direction, pulse);
    if (game->player.is_attacking) {
        view_stroke_rect(v, px - (psz * (int32_t)DUNGEON_U32_TWO), py - (psz * (int32_t)DUNGEON_U32_TWO), psz * (int32_t)DUNGEON_U32_FOUR, psz * (int32_t)DUNGEON_U32_FOUR, DUNGEON_HEX_ATTACK_SLASH);
    }
}

static void view_render_hud(DungeonView *v, const DungeonGame *game)
{
    view_fill_rect(v, DUNGEON_VIEW_HUD_X - (int32_t)DUNGEON_U32_FOUR, DUNGEON_VIEW_HUD_Y - (int32_t)DUNGEON_U32_FOUR, DUNGEON_VIEW_BAR_WIDTH + (int32_t)DUNGEON_U32_EIGHT, DUNGEON_VIEW_BAR_HEIGHT + (int32_t)DUNGEON_U32_EIGHT, DUNGEON_HEX_PANEL_BG);
    view_stroke_rect(v, DUNGEON_VIEW_HUD_X - (int32_t)DUNGEON_U32_FOUR, DUNGEON_VIEW_HUD_Y - (int32_t)DUNGEON_U32_FOUR, DUNGEON_VIEW_BAR_WIDTH + (int32_t)DUNGEON_U32_EIGHT, DUNGEON_VIEW_BAR_HEIGHT + (int32_t)DUNGEON_U32_EIGHT, DUNGEON_HEX_PANEL_BORDER);
    int32_t hp_fill = (int32_t)((game->player.health / game->player.max_health) * (float)DUNGEON_VIEW_BAR_WIDTH);
    view_fill_rect(v, DUNGEON_VIEW_HUD_X, DUNGEON_VIEW_HUD_Y, DUNGEON_VIEW_BAR_WIDTH, DUNGEON_VIEW_BAR_HEIGHT, DUNGEON_HEX_HP_RED);
    view_fill_rect(v, DUNGEON_VIEW_HUD_X, DUNGEON_VIEW_HUD_Y, hp_fill, DUNGEON_VIEW_BAR_HEIGHT, DUNGEON_HEX_HP_GREEN);

    int32_t weapon_y = (int32_t)v->height - (int32_t)DUNGEON_U32_THIRTY;
    view_fill_rect(v, DUNGEON_VIEW_HUD_X - (int32_t)DUNGEON_U32_FOUR, weapon_y - (int32_t)DUNGEON_U32_FOUR, DUNGEON_VIEW_BAR_WIDTH + (int32_t)DUNGEON_U32_EIGHT, (int32_t)DUNGEON_U32_TWENTY, DUNGEON_HEX_PANEL_BG);
    view_stroke_rect(v, DUNGEON_VIEW_HUD_X - (int32_t)DUNGEON_U32_FOUR, weapon_y - (int32_t)DUNGEON_U32_FOUR, DUNGEON_VIEW_BAR_WIDTH + (int32_t)DUNGEON_U32_EIGHT, (int32_t)DUNGEON_U32_TWENTY, DUNGEON_HEX_PANEL_BORDER);
    uint32_t enchant_hex = view_get_enchant_hex(game->inventory.weapon.enchantment);
    view_fill_rect(v, DUNGEON_VIEW_HUD_X, weapon_y, (int32_t)DUNGEON_U32_TWELVE, (int32_t)DUNGEON_U32_TWELVE, enchant_hex);
    for (uint32_t t = DUNGEON_U32_ZERO; t <= game->inventory.weapon.tier; t += DUNGEON_U32_ONE) {
        view_fill_rect(v, DUNGEON_VIEW_HUD_X + (int32_t)DUNGEON_U32_SIXTEEN + ((int32_t)t * (int32_t)DUNGEON_U32_FOURTEEN), weapon_y + (int32_t)DUNGEON_U32_TWO, (int32_t)DUNGEON_U32_TEN, (int32_t)DUNGEON_U32_EIGHT, DUNGEON_HEX_GOLD);
    }
}

static void view_render_minimap(DungeonView *v, const DungeonGame *game)
{
    int32_t mx = DUNGEON_VIEW_MINIMAP_X;
    int32_t my = DUNGEON_VIEW_MINIMAP_Y;
    int32_t msz = DUNGEON_VIEW_MINIMAP_SIZE;
    view_fill_rect(v, mx, my, msz, msz, DUNGEON_HEX_FOG);
    view_stroke_rect(v, mx, my, msz, msz, DUNGEON_HEX_BRICK_MAIN);
    for (uint32_t r = DUNGEON_U32_ZERO; r < DUNGEON_GRID_HEIGHT; r += DUNGEON_U32_ONE) {
        for (uint32_t c = DUNGEON_U32_ZERO; c < DUNGEON_GRID_WIDTH; c += DUNGEON_U32_ONE) {
            if (!dungeon_minimap_is_explored(&game->minimap, c, r)) {
                continue;
            }
            uint32_t ttype = DUNGEON_TILE_WALL;
            engine_result_ignore(dungeon_matrix_get(&game->matrix, c, r, &ttype));
            uint32_t mcol = (ttype == DUNGEON_TILE_WALL) ? DUNGEON_HEX_BRICK_MAIN :
                            (ttype == DUNGEON_TILE_CHEST) ? DUNGEON_HEX_GOLD : DUNGEON_HEX_FLOOR;
            view_fill_rect(v, mx + (int32_t)(c * DUNGEON_U32_TWO), my + (int32_t)(r * DUNGEON_U32_TWO), (int32_t)DUNGEON_U32_TWO, (int32_t)DUNGEON_U32_TWO, mcol);
        }
    }
    for (uint32_t idx = DUNGEON_U32_ZERO; idx < game->enemies.enemy_count; idx += DUNGEON_U32_ONE) {
        const DungeonEnemy *e = &game->enemies.enemies[idx];
        if (!e->is_alive) {
            continue;
        }
        uint32_t ec = DUNGEON_U32_ZERO;
        uint32_t er = DUNGEON_U32_ZERO;
        if (dungeon_matrix_world_to_tile(e->position.x, e->position.y, &ec, &er) == ENGINE_RESULT_OK) {
            if (dungeon_minimap_is_explored(&game->minimap, ec, er)) {
                uint32_t dot_col = (e->type == DUNGEON_ENEMY_TYPE_BOSS) ? DUNGEON_HEX_BOSS : DUNGEON_HEX_HP_RED;
                view_fill_rect(v, mx + (int32_t)(ec * DUNGEON_U32_TWO), my + (int32_t)(er * DUNGEON_U32_TWO), (int32_t)DUNGEON_U32_THREE, (int32_t)DUNGEON_U32_THREE, dot_col);
            }
        }
    }
    uint32_t pc = DUNGEON_U32_ZERO;
    uint32_t pr = DUNGEON_U32_ZERO;
    if (dungeon_matrix_world_to_tile(game->player.position.x, game->player.position.y, &pc, &pr) == ENGINE_RESULT_OK) {
        view_fill_rect(v, mx + (int32_t)(pc * DUNGEON_U32_TWO), my + (int32_t)(pr * DUNGEON_U32_TWO), (int32_t)DUNGEON_U32_THREE, (int32_t)DUNGEON_U32_THREE, DUNGEON_HEX_PLAYER);
    }
}

EngineResult dungeon_view_create(Allocator *allocator, uint32_t width, uint32_t height, DungeonView **out_view)
{
    if (allocator == NULL || out_view == NULL || width == DUNGEON_U32_ZERO || height == DUNGEON_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_view = NULL;
    DungeonView *v = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(DungeonView), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&v);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    v->allocator = allocator;
    v->width = width;
    v->height = height;
    size_t pixel_bytes = (size_t)width * (size_t)height * sizeof(uint32_t);
    res = allocator_alloc_zeroed(allocator, pixel_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&v->pixels);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, v, sizeof(DungeonView)));
        return res;
    }
    *out_view = v;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_view_destroy(DungeonView *view)
{
    if (view == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = view->allocator;
    if (view->pixels != NULL) {
        size_t pixel_bytes = (size_t)view->width * (size_t)view->height * sizeof(uint32_t);
        engine_result_ignore(allocator_free(allocator, view->pixels, pixel_bytes));
    }
    return allocator_free(allocator, view, sizeof(DungeonView));
}

EngineResult dungeon_view_render(DungeonView *view, const DungeonGame *game, PlatformWindow *window, float delta_seconds)
{
    if (view == NULL || game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    view->elapsed_time += delta_seconds;
    float pulse = DUNGEON_VIEW_HALF_F32 + (DUNGEON_VIEW_HALF_F32 * sinf(view->elapsed_time * DUNGEON_VIEW_PULSE_SPEED));
    view_fill_rect(view, (int32_t)DUNGEON_U32_ZERO, (int32_t)DUNGEON_U32_ZERO, (int32_t)view->width, (int32_t)view->height, DUNGEON_HEX_BG);
    float cam_x = game->player.position.x - ((float)view->width * DUNGEON_VIEW_HALF_F32);
    float cam_y = game->player.position.y - ((float)view->height * DUNGEON_VIEW_HALF_F32);
    view_render_tiles(view, game, cam_x, cam_y);
    view_render_entities(view, game, cam_x, cam_y, pulse);
    view_render_hud(view, game);
    view_render_minimap(view, game);
    if (window != NULL) {
        engine_result_ignore(platform_window_present_framebuffer(window, view->pixels, view->width, view->height));
    }
    return ENGINE_RESULT_OK;
}

const uint32_t *dungeon_view_get_pixel_buffer(const DungeonView *view)
{
    return (view != NULL) ? view->pixels : NULL;
}

uint32_t dungeon_view_get_width(const DungeonView *view)
{
    return (view != NULL) ? view->width : DUNGEON_U32_ZERO;
}

uint32_t dungeon_view_get_height(const DungeonView *view)
{
    return (view != NULL) ? view->height : DUNGEON_U32_ZERO;
}
