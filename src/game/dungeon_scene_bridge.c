#include "game/dungeon_scene_bridge.h"
#include <string.h>
#include "game/dungeon_defs.h"
#include "game/dungeon_player.h"
#include "game/dungeon_scene_bridge_defs.h"
#include "game/dungeon_tile.h"

static float parse_float_val(const char *str, size_t len)
{
    if (str == NULL || len == DUNGEON_SCENE_ZERO_SZ) { return DUNGEON_SCENE_ZERO_F32; }
    size_t idx = DUNGEON_SCENE_ZERO_SZ;
    bool neg = false;
    if (str[idx] == DUNGEON_SCENE_CHAR_MINUS) {
        neg = true;
        idx += DUNGEON_SCENE_STEP_SZ;
    }
    float int_part = DUNGEON_SCENE_ZERO_F32;
    while (idx < len && str[idx] >= DUNGEON_SCENE_CHAR_ZERO && str[idx] <= DUNGEON_SCENE_CHAR_NINE) {
        int_part = (int_part * DUNGEON_SCENE_DECIMAL_BASE) + (float)(str[idx] - DUNGEON_SCENE_CHAR_ZERO);
        idx += DUNGEON_SCENE_STEP_SZ;
    }
    if (idx < len && str[idx] == DUNGEON_SCENE_CHAR_DOT) {
        idx += DUNGEON_SCENE_STEP_SZ;
        float frac = DUNGEON_SCENE_ZERO_F32;
        float div = DUNGEON_SCENE_DECIMAL_BASE;
        while (idx < len && str[idx] >= DUNGEON_SCENE_CHAR_ZERO && str[idx] <= DUNGEON_SCENE_CHAR_NINE) {
            frac += (float)(str[idx] - DUNGEON_SCENE_CHAR_ZERO) / div;
            div *= DUNGEON_SCENE_DECIMAL_BASE;
            idx += DUNGEON_SCENE_STEP_SZ;
        }
        int_part += frac;
    }
    return neg ? -int_part : int_part;
}

static bool find_key(const char *block, size_t block_len, const char *key, size_t *out_start, size_t *out_len)
{
    size_t klen = strlen(key);
    for (size_t i = DUNGEON_SCENE_ZERO_SZ; i + klen + DUNGEON_SCENE_U32_THREE < block_len; i += DUNGEON_SCENE_STEP_SZ) {
        if (block[i] == DUNGEON_SCENE_CHAR_QUOTE && strncmp(block + i + DUNGEON_SCENE_U32_ONE, key, klen) == (int)DUNGEON_SCENE_U32_ZERO && block[i + DUNGEON_SCENE_U32_ONE + klen] == DUNGEON_SCENE_CHAR_QUOTE) {
            size_t p = i + DUNGEON_SCENE_U32_ONE + klen + DUNGEON_SCENE_U32_ONE;
            while (p < block_len && (block[p] == DUNGEON_SCENE_CHAR_SPACE || block[p] == DUNGEON_SCENE_CHAR_COLON)) {
                p += DUNGEON_SCENE_STEP_SZ;
            }
            if (p >= block_len) { return false; }
            if (block[p] == DUNGEON_SCENE_CHAR_QUOTE) {
                p += DUNGEON_SCENE_STEP_SZ;
                size_t start = p;
                while (p < block_len && block[p] != DUNGEON_SCENE_CHAR_QUOTE) { p += DUNGEON_SCENE_STEP_SZ; }
                *out_start = start;
                *out_len = p - start;
                return true;
            }
            size_t start = p;
            while (p < block_len && block[p] != DUNGEON_SCENE_CHAR_COMMA && block[p] != DUNGEON_SCENE_CHAR_BRACE_CLOSE && block[p] != DUNGEON_SCENE_CHAR_SPACE) {
                p += DUNGEON_SCENE_STEP_SZ;
            }
            *out_start = start;
            *out_len = p - start;
            return true;
        }
    }
    return false;
}

static void fill_arena_floor(DungeonMatrix *matrix)
{
    uint32_t x0 = DUNGEON_SCENE_U32_ZERO;
    uint32_t y0 = DUNGEON_SCENE_U32_ZERO;
    uint32_t x1 = DUNGEON_SCENE_U32_ZERO;
    uint32_t y1 = DUNGEON_SCENE_U32_ZERO;
    if (dungeon_matrix_world_to_tile(DUNGEON_SCENE_CENTER_X - DUNGEON_SCENE_ROOM_HALF_W, DUNGEON_SCENE_CENTER_Y - DUNGEON_SCENE_ROOM_HALF_H, &x0, &y0) != ENGINE_RESULT_OK ||
        dungeon_matrix_world_to_tile(DUNGEON_SCENE_CENTER_X + DUNGEON_SCENE_ROOM_HALF_W, DUNGEON_SCENE_CENTER_Y + DUNGEON_SCENE_ROOM_HALF_H, &x1, &y1) != ENGINE_RESULT_OK) {
        return;
    }
    for (uint32_t ty = y0; ty <= y1 && ty < matrix->height; ty += DUNGEON_SCENE_STEP_SZ) {
        for (uint32_t tx = x0; tx <= x1 && tx < matrix->width; tx += DUNGEON_SCENE_STEP_SZ) {
            engine_result_ignore(dungeon_matrix_set(matrix, tx, ty, DUNGEON_TILE_FLOOR));
        }
    }
}

static float clamp_world_coord(float coord)
{
    if (coord < DUNGEON_SCENE_MIN_WORLD_COORD) { return DUNGEON_SCENE_MIN_WORLD_COORD; }
    if (coord > DUNGEON_SCENE_MAX_WORLD_COORD) { return DUNGEON_SCENE_MAX_WORLD_COORD; }
    return coord;
}

static void rasterize_wall_box(DungeonMatrix *matrix, float cx, float cy, float w, float h)
{
    float hw = w * DUNGEON_SCENE_HALF_FACTOR;
    float hh = h * DUNGEON_SCENE_HALF_FACTOR;
    uint32_t x0 = DUNGEON_SCENE_U32_ZERO;
    uint32_t y0 = DUNGEON_SCENE_U32_ZERO;
    uint32_t x1 = DUNGEON_SCENE_U32_ZERO;
    uint32_t y1 = DUNGEON_SCENE_U32_ZERO;
    if (dungeon_matrix_world_to_tile(clamp_world_coord(cx - hw), clamp_world_coord(cy - hh), &x0, &y0) != ENGINE_RESULT_OK ||
        dungeon_matrix_world_to_tile(clamp_world_coord(cx + hw), clamp_world_coord(cy + hh), &x1, &y1) != ENGINE_RESULT_OK) {
        return;
    }
    for (uint32_t ty = y0; ty <= y1 && ty < matrix->height; ty += DUNGEON_SCENE_STEP_SZ) {
        for (uint32_t tx = x0; tx <= x1 && tx < matrix->width; tx += DUNGEON_SCENE_STEP_SZ) {
            engine_result_ignore(dungeon_matrix_set(matrix, tx, ty, DUNGEON_TILE_WALL));
        }
    }
}

static uint32_t identify_enemy_type(const char *name_or_type, size_t len)
{
    if (len >= (size_t)DUNGEON_SCENE_U32_FOUR && strstr(name_or_type, DUNGEON_SCENE_KEY_BOSS) != NULL) { return DUNGEON_ENEMY_TYPE_BOSS; }
    if (len >= (size_t)DUNGEON_SCENE_U32_THREE && strstr(name_or_type, DUNGEON_SCENE_KEY_ORC) != NULL) { return DUNGEON_ENEMY_TYPE_ORC; }
    if (len >= (size_t)DUNGEON_SCENE_U32_EIGHT && strstr(name_or_type, DUNGEON_SCENE_KEY_SKELETON) != NULL) { return DUNGEON_ENEMY_TYPE_SKELETON; }
    return DUNGEON_ENEMY_TYPE_GOBLIN;
}

static void apply_entity_block(DungeonGame *game, const char *block, size_t block_len)
{
    size_t name_s = DUNGEON_SCENE_ZERO_SZ;
    size_t name_l = DUNGEON_SCENE_ZERO_SZ;
    size_t tag_s = DUNGEON_SCENE_ZERO_SZ;
    size_t tag_l = DUNGEON_SCENE_ZERO_SZ;
    size_t x_s = DUNGEON_SCENE_ZERO_SZ;
    size_t x_l = DUNGEON_SCENE_ZERO_SZ;
    size_t y_s = DUNGEON_SCENE_ZERO_SZ;
    size_t y_l = DUNGEON_SCENE_ZERO_SZ;
    size_t w_s = DUNGEON_SCENE_ZERO_SZ;
    size_t w_l = DUNGEON_SCENE_ZERO_SZ;
    size_t h_s = DUNGEON_SCENE_ZERO_SZ;
    size_t h_l = DUNGEON_SCENE_ZERO_SZ;
    size_t etype_s = DUNGEON_SCENE_ZERO_SZ;
    size_t etype_l = DUNGEON_SCENE_ZERO_SZ;

    bool has_name = find_key(block, block_len, DUNGEON_SCENE_KEY_NAME, &name_s, &name_l);
    bool has_tag = find_key(block, block_len, DUNGEON_SCENE_KEY_TAG, &tag_s, &tag_l);
    find_key(block, block_len, DUNGEON_SCENE_KEY_POS_X, &x_s, &x_l);
    find_key(block, block_len, DUNGEON_SCENE_KEY_POS_Y, &y_s, &y_l);
    find_key(block, block_len, DUNGEON_SCENE_KEY_COL_W, &w_s, &w_l);
    find_key(block, block_len, DUNGEON_SCENE_KEY_COL_H, &h_s, &h_l);
    bool has_etype = find_key(block, block_len, DUNGEON_SCENE_KEY_ENEMY_TYPE, &etype_s, &etype_l);

    float px = parse_float_val(block + x_s, x_l);
    float py = parse_float_val(block + y_s, y_l);
    float cw = parse_float_val(block + w_s, w_l);
    float ch = parse_float_val(block + h_s, h_l);
    float wx = clamp_world_coord(DUNGEON_SCENE_CENTER_X + px);
    float wy = clamp_world_coord(DUNGEON_SCENE_CENTER_Y - py);

    if ((has_name && strncmp(block + name_s, DUNGEON_SCENE_KEY_HERO, (size_t)DUNGEON_SCENE_U32_FOUR) == (int)DUNGEON_SCENE_U32_ZERO) ||
        (has_tag && strncmp(block + tag_s, DUNGEON_SCENE_KEY_PLAYER, (size_t)DUNGEON_SCENE_U32_SIX) == (int)DUNGEON_SCENE_U32_ZERO)) {
        engine_result_ignore(dungeon_player_init(&game->player, vec3_create(wx, wy, DUNGEON_SCENE_ZERO_F32)));
        game->player.health = DUNGEON_SCENE_DEFAULT_HP;
        game->player.max_health = DUNGEON_SCENE_DEFAULT_HP;
        return;
    }
    if (has_etype ||
        (has_name && strncmp(block + name_s, DUNGEON_SCENE_STR_ENEMY_PREFIX, (size_t)DUNGEON_SCENE_U32_SIX) == (int)DUNGEON_SCENE_U32_ZERO) ||
        (has_name && strncmp(block + name_s, DUNGEON_SCENE_STR_BOSS_PREFIX, (size_t)DUNGEON_SCENE_U32_FIVE) == (int)DUNGEON_SCENE_U32_ZERO) ||
        (has_name && strncmp(block + name_s, DUNGEON_SCENE_KEY_GOOMBA, (size_t)DUNGEON_SCENE_U32_SIX) == (int)DUNGEON_SCENE_U32_ZERO)) {
        const char *tptr = has_etype ? (block + etype_s) : (block + name_s);
        size_t tlen = has_etype ? etype_l : name_l;
        uint32_t etype = identify_enemy_type(tptr, tlen);
        uint32_t spawn_idx = DUNGEON_SCENE_U32_ZERO;
        if (dungeon_enemy_spawn(&game->enemies, vec3_create(wx, wy, DUNGEON_SCENE_ZERO_F32), etype, &spawn_idx) == ENGINE_RESULT_OK) {
            game->enemies.enemies[spawn_idx].is_alive = true;
        }
        return;
    }
    uint32_t tx = DUNGEON_SCENE_U32_ZERO;
    uint32_t ty = DUNGEON_SCENE_U32_ZERO;
    if (dungeon_matrix_world_to_tile(wx, wy, &tx, &ty) != ENGINE_RESULT_OK) { return; }
    if (has_name && (strstr(block + name_s, DUNGEON_SCENE_KEY_CHEST) != NULL ||
        strstr(block + name_s, DUNGEON_SCENE_KEY_COIN) != NULL ||
        strstr(block + name_s, DUNGEON_SCENE_KEY_QBLOCK) != NULL)) {
        engine_result_ignore(dungeon_matrix_set(&game->matrix, tx, ty, DUNGEON_TILE_CHEST));
        return;
    }
    if (has_name && (strstr(block + name_s, DUNGEON_SCENE_KEY_PORTAL) != NULL ||
        strstr(block + name_s, DUNGEON_SCENE_KEY_EXIT) != NULL ||
        strstr(block + name_s, DUNGEON_SCENE_KEY_PIPE) != NULL)) {
        engine_result_ignore(dungeon_matrix_set(&game->matrix, tx, ty, DUNGEON_TILE_EXIT));
        return;
    }
    if (has_name && (strstr(block + name_s, DUNGEON_SCENE_KEY_WALL) != NULL ||
        strstr(block + name_s, DUNGEON_SCENE_KEY_BRICK) != NULL)) {
        if (cw > DUNGEON_SCENE_ZERO_F32 && ch > DUNGEON_SCENE_ZERO_F32) {
            rasterize_wall_box(&game->matrix, wx, wy, cw, ch);
        } else {
            engine_result_ignore(dungeon_matrix_set(&game->matrix, tx, ty, DUNGEON_TILE_WALL));
        }
    }
}

EngineResult dungeon_scene_bridge_apply_text(DungeonGame *game, const char *json_text, size_t text_length)
{
    if (game == NULL || json_text == NULL || text_length == DUNGEON_SCENE_ZERO_SZ) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    engine_result_ignore(dungeon_matrix_clear(&game->matrix, DUNGEON_TILE_WALL));
    fill_arena_floor(&game->matrix);
    engine_result_ignore(dungeon_enemy_pool_init(&game->enemies));

    size_t scan_idx = DUNGEON_SCENE_ZERO_SZ;
    while (scan_idx < text_length && json_text[scan_idx] != DUNGEON_SCENE_CHAR_BRACKET_OPEN) {
        scan_idx += DUNGEON_SCENE_STEP_SZ;
    }
    while (scan_idx < text_length && json_text[scan_idx] != DUNGEON_SCENE_CHAR_BRACKET_CLOSE) {
        if (json_text[scan_idx] == DUNGEON_SCENE_CHAR_BRACE_OPEN) {
            size_t block_start = scan_idx;
            size_t depth = (size_t)DUNGEON_SCENE_U32_ONE;
            scan_idx += DUNGEON_SCENE_STEP_SZ;
            while (scan_idx < text_length && depth > (size_t)DUNGEON_SCENE_U32_ZERO) {
                if (json_text[scan_idx] == DUNGEON_SCENE_CHAR_BRACE_OPEN) { depth += DUNGEON_SCENE_STEP_SZ; }
                else if (json_text[scan_idx] == DUNGEON_SCENE_CHAR_BRACE_CLOSE) { depth -= DUNGEON_SCENE_STEP_SZ; }
                scan_idx += DUNGEON_SCENE_STEP_SZ;
            }
            if (depth == (size_t)DUNGEON_SCENE_U32_ZERO) {
                apply_entity_block(game, json_text + block_start, scan_idx - block_start);
            }
        } else {
            scan_idx += DUNGEON_SCENE_STEP_SZ;
        }
    }
    uint32_t ptx = DUNGEON_SCENE_U32_ZERO;
    uint32_t pty = DUNGEON_SCENE_U32_ZERO;
    if (dungeon_matrix_world_to_tile(game->player.position.x, game->player.position.y, &ptx, &pty) == ENGINE_RESULT_OK) {
        engine_result_ignore(dungeon_minimap_init(&game->minimap, DUNGEON_MINIMAP_OFFSET_X, DUNGEON_MINIMAP_OFFSET_Y, DUNGEON_MINIMAP_PIXEL_SIZE));
        engine_result_ignore(dungeon_minimap_reveal_around(&game->minimap, ptx, pty, DUNGEON_SCENE_REVEAL_RADIUS));
    }
    game->state = DUNGEON_STATE_PLAYING;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_scene_bridge_load_vfs(DungeonGame *game, const VfsContext *vfs, StringView uri, Allocator *scratch_allocator)
{
    if (game == NULL || vfs == NULL || scratch_allocator == NULL || uri.length_bytes == DUNGEON_SCENE_ZERO_SZ) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint8_t *buffer = NULL;
    size_t size = DUNGEON_SCENE_ZERO_SZ;
    EngineResult res = vfs_context_read_entire_file(vfs, uri, scratch_allocator, &buffer, &size);
    if (res != ENGINE_RESULT_OK || buffer == NULL || size == DUNGEON_SCENE_ZERO_SZ) {
        return res;
    }
    res = dungeon_scene_bridge_apply_text(game, (const char *)buffer, size);
    engine_result_ignore(allocator_free(scratch_allocator, buffer, size));
    return res;
}
