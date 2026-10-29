#include "game/dungeon_view.h"
#include <math.h>
#include <string.h>
#include "game/dungeon_floor.h"
#include "game/dungeon_lighting.h"
#include "game/dungeon_menu.h"
#include "game/dungeon_particles.h"
#include "game/dungeon_projectile.h"
#include "game/dungeon_shake.h"
#include "game/dungeon_slash.h"
#include "game/dungeon_sprite.h"
#include "game/dungeon_text.h"
#include "game/dungeon_tile.h"
#include "game/dungeon_trap.h"
#include "game/dungeon_ui.h"
#include "memory/memory_defs.h"

struct DungeonView {
    Allocator *allocator;
    uint32_t *pixels;
    uint32_t width;
    uint32_t height;
    float elapsed_time;
};

static void view_fill_rect(DungeonView *v, int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t color)
{
    int32_t x0 = (rx < (int32_t)DUNGEON_U32_ZERO) ? (int32_t)DUNGEON_U32_ZERO : rx;
    int32_t y0 = (ry < (int32_t)DUNGEON_U32_ZERO) ? (int32_t)DUNGEON_U32_ZERO : ry;
    int32_t x1 = (rx + rw > (int32_t)v->width) ? (int32_t)v->width : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)v->height) ? (int32_t)v->height : (ry + rh);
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
    int32_t half = sz / (int32_t)DUNGEON_U32_TWO;
    view_fill_rect(v, sx, sy, sz, sz, DUNGEON_HEX_BRICK_MAIN);
    view_fill_rect(v, sx, sy + half - (int32_t)DUNGEON_U32_ONE, sz, (int32_t)DUNGEON_U32_TWO, DUNGEON_HEX_BRICK_MORTAR);
    view_fill_rect(v, sx + half - (int32_t)DUNGEON_U32_ONE, sy, (int32_t)DUNGEON_U32_TWO, half, DUNGEON_HEX_BRICK_MORTAR);
    view_fill_rect(v, sx, sy + half, (int32_t)DUNGEON_U32_ONE, half, DUNGEON_HEX_BRICK_MORTAR);
    view_fill_rect(v, sx + sz - (int32_t)DUNGEON_U32_ONE, sy + half, (int32_t)DUNGEON_U32_ONE, half, DUNGEON_HEX_BRICK_MORTAR);
    view_fill_rect(v, sx, sy, sz, (int32_t)DUNGEON_U32_ONE, DUNGEON_HEX_BRICK_HIGHLIGHT);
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
    uint32_t wall_col = DUNGEON_HEX_BRICK_MAIN;
    uint32_t floor_col = DUNGEON_HEX_FLOOR;
    engine_result_ignore(dungeon_floor_get_colors(&game->floor, &wall_col, &floor_col));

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
                view_fill_rect(v, sx, sy, DUNGEON_VIEW_TILE_SIZE, DUNGEON_VIEW_TILE_SIZE, ((col + row) % DUNGEON_U32_TWO == DUNGEON_U32_ZERO) ? floor_col : DUNGEON_HEX_FLOOR_ALT);
            } else if (tile_type == DUNGEON_TILE_CHEST) {
                view_fill_rect(v, sx, sy, DUNGEON_VIEW_TILE_SIZE, DUNGEON_VIEW_TILE_SIZE, floor_col);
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

static void view_render_entities(DungeonView *v, const DungeonGame *game, float cam_x, float cam_y)
{
    for (uint32_t idx = DUNGEON_U32_ZERO; idx < game->enemies.enemy_count; idx += DUNGEON_U32_ONE) {
        const DungeonEnemy *e = &game->enemies.enemies[idx];
        if (!e->is_alive) {
            continue;
        }
        int32_t ex = (int32_t)(e->position.x - cam_x);
        int32_t ey = (int32_t)(e->position.y - cam_y);
        uint32_t stype = (e->type == DUNGEON_ENEMY_TYPE_BOSS) ? DUNGEON_SPRITE_TYPE_DRAGON :
                         (e->type == DUNGEON_ENEMY_TYPE_ORC) ? DUNGEON_SPRITE_TYPE_TROLL : DUNGEON_SPRITE_TYPE_GOBLIN;
        bool emoving = e->is_aggro;
        bool eattacking = (e->attack_cooldown > (DUNGEON_ENEMY_ATTACK_COOLDOWN * DUNGEON_VIEW_HALF_F32));
        uint32_t eframe = dungeon_sprite_compute_frame(v->elapsed_time, emoving, eattacking);
        bool eflip = (e->position.x > game->player.position.x);
        dungeon_sprite_draw(v->pixels, v->width, v->height, stype, ex, ey, eframe, eflip, DUNGEON_PAL_TRANSPARENT);

        int32_t esz = (e->type == DUNGEON_ENEMY_TYPE_BOSS) ? DUNGEON_VIEW_BOSS_RENDER_SIZE : DUNGEON_VIEW_ENEMY_RENDER_SIZE;
        int32_t bar_w = DUNGEON_VIEW_OVERHEAD_HP_W;
        int32_t fill_w = (int32_t)((e->health / e->max_health) * (float)bar_w);
        view_fill_rect(v, ex - (bar_w / (int32_t)DUNGEON_U32_TWO), ey - (esz / (int32_t)DUNGEON_U32_TWO) - DUNGEON_VIEW_OVERHEAD_HP_OFFSET_Y, bar_w, DUNGEON_VIEW_OVERHEAD_HP_H, DUNGEON_HEX_HP_RED);
        view_fill_rect(v, ex - (bar_w / (int32_t)DUNGEON_U32_TWO), ey - (esz / (int32_t)DUNGEON_U32_TWO) - DUNGEON_VIEW_OVERHEAD_HP_OFFSET_Y, fill_w, DUNGEON_VIEW_OVERHEAD_HP_H, DUNGEON_HEX_HP_GREEN);
    }
    int32_t px = (int32_t)(game->player.position.x - cam_x);
    int32_t py = (int32_t)(game->player.position.y - cam_y);
    uint32_t pframe = dungeon_sprite_compute_frame(v->elapsed_time, game->player.is_moving, game->player.is_attacking);
    bool pflip = (game->player.facing_direction == DUNGEON_DIR_WEST);
    uint32_t glow_hex = view_get_enchant_hex(game->inventory.weapon.enchantment);
    dungeon_sprite_draw_knight(v->pixels, v->width, v->height, px, py, pframe, pflip, glow_hex, game->inventory.weapon.tier, game->player.combo_count);
    if (game->player.is_attacking) {
        engine_result_ignore(dungeon_slash_render(
            v->pixels,
            v->width,
            v->height,
            game->player.position.x,
            game->player.position.y,
            cam_x,
            cam_y,
            game->player.facing_direction,
            game->inventory.weapon.tier,
            game->player.combo_count,
            game->player.swing_timer,
            game->player.attack_cooldown,
            glow_hex));
    }
}

static void view_render_minimap(DungeonView *v, const DungeonGame *game)
{
    int32_t mx = DUNGEON_VIEW_MINIMAP_X;
    int32_t my = DUNGEON_VIEW_MINIMAP_Y;
    int32_t msz = DUNGEON_VIEW_MINIMAP_SIZE;
    view_fill_rect(v, mx, my, msz, msz, DUNGEON_HEX_FOG);
    view_stroke_rect(v, mx, my, msz, msz, DUNGEON_HEX_PANEL_BORDER);
    view_stroke_rect(v, mx - (int32_t)DUNGEON_U32_ONE, my - (int32_t)DUNGEON_U32_ONE, msz + (int32_t)DUNGEON_U32_TWO, msz + (int32_t)DUNGEON_U32_TWO, DUNGEON_HEX_GOLD);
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
        uint32_t tc = DUNGEON_U32_ZERO;
        uint32_t tr = DUNGEON_U32_ZERO;
        if (dungeon_matrix_world_to_tile(e->position.x, e->position.y, &tc, &tr) == ENGINE_RESULT_OK) {
            if (dungeon_minimap_is_explored(&game->minimap, tc, tr)) {
                uint32_t ecol = (e->type == DUNGEON_ENEMY_TYPE_BOSS) ? DUNGEON_HEX_HP_RED : DUNGEON_HEX_GOBLIN;
                view_fill_rect(v, mx + (int32_t)(tc * DUNGEON_U32_TWO), my + (int32_t)(tr * DUNGEON_U32_TWO), (int32_t)DUNGEON_U32_TWO, (int32_t)DUNGEON_U32_TWO, ecol);
            }
        }
    }
    uint32_t ptc = DUNGEON_U32_ZERO;
    uint32_t ptr = DUNGEON_U32_ZERO;
    if (dungeon_matrix_world_to_tile(game->player.position.x, game->player.position.y, &ptc, &ptr) == ENGINE_RESULT_OK) {
        view_fill_rect(v, mx + (int32_t)(ptc * DUNGEON_U32_TWO), my + (int32_t)(ptr * DUNGEON_U32_TWO), (int32_t)DUNGEON_U32_TWO, (int32_t)DUNGEON_U32_TWO, DUNGEON_HEX_PLAYER);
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
    view_fill_rect(view, (int32_t)DUNGEON_U32_ZERO, (int32_t)DUNGEON_U32_ZERO, (int32_t)view->width, (int32_t)view->height, DUNGEON_HEX_BG);
    float cam_x = game->player.position.x - ((float)view->width * DUNGEON_VIEW_HALF_F32);
    float cam_y = game->player.position.y - ((float)view->height * DUNGEON_VIEW_HALF_F32);
    float shake_x = DUNGEON_F32_ZERO;
    float shake_y = DUNGEON_F32_ZERO;
    engine_result_ignore(dungeon_shake_get_offset(&game->shake, &shake_x, &shake_y));
    cam_x += shake_x;
    cam_y += shake_y;

    view_render_tiles(view, game, cam_x, cam_y);
    engine_result_ignore(dungeon_trap_render(&game->traps, view->pixels, view->width, view->height, cam_x, cam_y));
    view_render_entities(view, game, cam_x, cam_y);
    engine_result_ignore(dungeon_projectile_render(&game->projectiles, view->pixels, view->width, view->height, cam_x, cam_y));
    engine_result_ignore(dungeon_particles_render(&game->particles, view->pixels, view->width, view->height, cam_x, cam_y));
    int32_t torch_x = (int32_t)(game->player.position.x - cam_x);
    int32_t torch_y = (int32_t)(game->player.position.y - cam_y);
    engine_result_ignore(dungeon_lighting_apply(view->pixels, view->width, view->height, torch_x, torch_y, DUNGEON_VIEW_TORCH_INNER, DUNGEON_VIEW_TORCH_OUTER, DUNGEON_VIEW_TORCH_AMBIENT));
    engine_result_ignore(dungeon_text_render(&game->texts, view->pixels, view->width, view->height, cam_x, cam_y));

    if (game->state == DUNGEON_STATE_PLAYING || game->state == DUNGEON_STATE_INVENTORY) {
        dungeon_ui_render_hud(view->pixels, view->width, view->height, game);
        view_render_minimap(view, game);
    } else if (game->state == DUNGEON_STATE_VICTORY) {
        dungeon_ui_render_victory(view->pixels, view->width, view->height, game, view->elapsed_time);
    } else if (game->state == DUNGEON_STATE_GAME_OVER) {
        dungeon_ui_render_game_over(view->pixels, view->width, view->height, game, view->elapsed_time);
    }

    if (game->menu != NULL) {
        dungeon_menu_render(game->menu, view->pixels, view->width, view->height);
        dungeon_menu_apply_crt(game->menu, view->pixels, view->width, view->height);
    }
    if (window != NULL) {
        engine_result_ignore(platform_window_present_framebuffer(window, view->pixels, view->width, view->height));
    }
    return ENGINE_RESULT_OK;
}

const uint32_t *dungeon_view_get_pixel_buffer(const DungeonView *view)
{
    return (view != NULL) ? view->pixels : NULL;
}

uint32_t *dungeon_view_get_pixels_mut(DungeonView *view)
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