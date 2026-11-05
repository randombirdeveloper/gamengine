#include "game/dungeon_scene_bridge.h"
#include <string.h>
#include "game/dungeon_defs.h"
#include "game/dungeon_player.h"
#include "game/dungeon_scene_bridge_defs.h"
#include "game/dungeon_tile.h"
#include "game/dungeon_trap.h"
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"

static bool slice_contains(const char *slice, size_t slice_len, const char *needle)
{
    if (slice == NULL || needle == NULL) { return false; }
    size_t nlen = strlen(needle);
    if (nlen == DUNGEON_SCENE_ZERO_SZ || slice_len < nlen) { return false; }
    for (size_t i = DUNGEON_SCENE_ZERO_SZ; i + nlen <= slice_len; i += DUNGEON_SCENE_STEP_SZ) {
        if (strncmp(slice + i, needle, nlen) == (int)DUNGEON_SCENE_U32_ZERO) { return true; }
    }
    return false;
}

static float parse_float_val(const char *str, size_t len)
{
    if (str == NULL || len == DUNGEON_SCENE_ZERO_SZ) { return DUNGEON_SCENE_ZERO_F32; }
    bool neg = (str[DUNGEON_SCENE_ZERO_SZ] == DUNGEON_SCENE_CHAR_MINUS);
    size_t idx = neg ? DUNGEON_SCENE_STEP_SZ : DUNGEON_SCENE_ZERO_SZ;
    float val = DUNGEON_SCENE_ZERO_F32;
    while (idx < len && str[idx] >= DUNGEON_SCENE_CHAR_ZERO && str[idx] <= DUNGEON_SCENE_CHAR_NINE) {
        val = (val * DUNGEON_SCENE_DECIMAL_BASE) + (float)(str[idx] - DUNGEON_SCENE_CHAR_ZERO);
        idx += DUNGEON_SCENE_STEP_SZ;
    }
    if (idx < len && str[idx] == DUNGEON_SCENE_CHAR_DOT) {
        idx += DUNGEON_SCENE_STEP_SZ;
        float div = DUNGEON_SCENE_DECIMAL_BASE;
        while (idx < len && str[idx] >= DUNGEON_SCENE_CHAR_ZERO && str[idx] <= DUNGEON_SCENE_CHAR_NINE) {
            val += (float)(str[idx] - DUNGEON_SCENE_CHAR_ZERO) / div;
            div *= DUNGEON_SCENE_DECIMAL_BASE;
            idx += DUNGEON_SCENE_STEP_SZ;
        }
    }
    return neg ? -val : val;
}

static uint32_t hex_digit_val(char c)
{
    if (c >= DUNGEON_SCENE_CHAR_ZERO && c <= DUNGEON_SCENE_CHAR_NINE) { return (uint32_t)(c - DUNGEON_SCENE_CHAR_ZERO); }
    if (c >= DUNGEON_SCENE_CHAR_HEX_A_UPPER && c <= DUNGEON_SCENE_CHAR_HEX_F_UPPER) { return (uint32_t)(c - DUNGEON_SCENE_CHAR_HEX_A_UPPER) + DUNGEON_SCENE_HEX_OFFSET; }
    if (c >= DUNGEON_SCENE_CHAR_HEX_A_LOWER && c <= DUNGEON_SCENE_CHAR_HEX_F_LOWER) { return (uint32_t)(c - DUNGEON_SCENE_CHAR_HEX_A_LOWER) + DUNGEON_SCENE_HEX_OFFSET; }
    return DUNGEON_SCENE_U32_ZERO;
}

static bool find_key(const char *block, size_t block_len, const char *key, size_t *out_start, size_t *out_len)
{
    size_t klen = strlen(key);
    for (size_t i = DUNGEON_SCENE_ZERO_SZ; i + klen + DUNGEON_SCENE_U32_THREE < block_len; i += DUNGEON_SCENE_STEP_SZ) {
        if (block[i] != DUNGEON_SCENE_CHAR_QUOTE || strncmp(block + i + DUNGEON_SCENE_U32_ONE, key, klen) != (int)DUNGEON_SCENE_U32_ZERO || block[i + DUNGEON_SCENE_U32_ONE + klen] != DUNGEON_SCENE_CHAR_QUOTE) { continue; }
        size_t p = i + DUNGEON_SCENE_U32_ONE + klen + DUNGEON_SCENE_U32_ONE;
        while (p < block_len && (block[p] == DUNGEON_SCENE_CHAR_SPACE || block[p] == DUNGEON_SCENE_CHAR_COLON)) { p += DUNGEON_SCENE_STEP_SZ; }
        if (p >= block_len) { return false; }
        if (block[p] == DUNGEON_SCENE_CHAR_QUOTE) {
            p += DUNGEON_SCENE_STEP_SZ;
            *out_start = p;
            while (p < block_len && block[p] != DUNGEON_SCENE_CHAR_QUOTE) { p += DUNGEON_SCENE_STEP_SZ; }
            *out_len = p - *out_start;
            return true;
        }
        *out_start = p;
        while (p < block_len && block[p] != DUNGEON_SCENE_CHAR_COMMA && block[p] != DUNGEON_SCENE_CHAR_BRACE_CLOSE && block[p] != DUNGEON_SCENE_CHAR_SPACE) { p += DUNGEON_SCENE_STEP_SZ; }
        if ((p - *out_start) == DUNGEON_SCENE_NULL_LEN && strncmp(block + *out_start, DUNGEON_SCENE_STR_NULL, DUNGEON_SCENE_NULL_LEN) == (int)DUNGEON_SCENE_U32_ZERO) { return false; }
        *out_len = p - *out_start;
        return true;
    }
    return false;
}

static bool has_key(const char *block, size_t block_len, const char *key)
{
    size_t s = DUNGEON_SCENE_ZERO_SZ, l = DUNGEON_SCENE_ZERO_SZ;
    return find_key(block, block_len, key, &s, &l) && (l > DUNGEON_SCENE_ZERO_SZ);
}

static float find_float_or(const char *block, size_t block_len, const char *key, float fallback)
{
    size_t s = DUNGEON_SCENE_ZERO_SZ, l = DUNGEON_SCENE_ZERO_SZ;
    return find_key(block, block_len, key, &s, &l) ? parse_float_val(block + s, l) : fallback;
}

static bool key_has_substr(const char *block, size_t block_len, const char *key, const char *needle)
{
    size_t s = DUNGEON_SCENE_ZERO_SZ, l = DUNGEON_SCENE_ZERO_SZ;
    return find_key(block, block_len, key, &s, &l) && slice_contains(block + s, l, needle);
}

static float clamp_world_coord(float coord)
{
    return coord < DUNGEON_SCENE_MIN_WORLD_COORD ? DUNGEON_SCENE_MIN_WORLD_COORD : (coord > DUNGEON_SCENE_MAX_WORLD_COORD ? DUNGEON_SCENE_MAX_WORLD_COORD : coord);
}

static void fill_world_rect(DungeonMatrix *matrix, float min_x, float min_y, float max_x, float max_y, uint8_t tile)
{
    uint32_t x0 = DUNGEON_SCENE_U32_ZERO, y0 = DUNGEON_SCENE_U32_ZERO, x1 = DUNGEON_SCENE_U32_ZERO, y1 = DUNGEON_SCENE_U32_ZERO;
    if (dungeon_matrix_world_to_tile(clamp_world_coord(min_x), clamp_world_coord(min_y), &x0, &y0) != ENGINE_RESULT_OK ||
        dungeon_matrix_world_to_tile(clamp_world_coord(max_x), clamp_world_coord(max_y), &x1, &y1) != ENGINE_RESULT_OK) { return; }
    for (uint32_t ty = y0; ty <= y1 && ty < matrix->height; ty += DUNGEON_SCENE_STEP_SZ) {
        for (uint32_t tx = x0; tx <= x1 && tx < matrix->width; tx += DUNGEON_SCENE_STEP_SZ) {
            uint32_t prev = DUNGEON_TILE_EMPTY;
            if (tile == DUNGEON_TILE_WALL && dungeon_matrix_get(matrix, tx, ty, &prev) == ENGINE_RESULT_OK &&
                (prev == DUNGEON_TILE_EXIT || prev == DUNGEON_TILE_CHEST || prev == DUNGEON_TILE_DOOR)) { continue; }
            engine_result_ignore(dungeon_matrix_set(matrix, tx, ty, tile));
        }
    }
}

static uint32_t identify_enemy_type(const char *block, size_t block_len)
{
    if (key_has_substr(block, block_len, DUNGEON_SCENE_KEY_ENEMY_TYPE, DUNGEON_SCENE_KEY_BOSS) || key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_BOSS)) { return DUNGEON_ENEMY_TYPE_BOSS; }
    if (key_has_substr(block, block_len, DUNGEON_SCENE_KEY_ENEMY_TYPE, DUNGEON_SCENE_KEY_ORC) || key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_ORC)) { return DUNGEON_ENEMY_TYPE_ORC; }
    if (key_has_substr(block, block_len, DUNGEON_SCENE_KEY_ENEMY_TYPE, DUNGEON_SCENE_KEY_SKELETON) || key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_SKELETON)) { return DUNGEON_ENEMY_TYPE_SKELETON; }
    return DUNGEON_ENEMY_TYPE_GOBLIN;
}

static bool is_player_block(const char *b, size_t blen)
{
    return key_has_substr(b, blen, DUNGEON_SCENE_KEY_TAG, DUNGEON_SCENE_KEY_PLAYER) || key_has_substr(b, blen, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_PLAYER) ||
           key_has_substr(b, blen, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_HERO) || key_has_substr(b, blen, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_MARIO);
}

static bool is_enemy_block(const char *b, size_t blen)
{
    return has_key(b, blen, DUNGEON_SCENE_KEY_ENEMY_TYPE) || key_has_substr(b, blen, DUNGEON_SCENE_KEY_TAG, DUNGEON_SCENE_KEY_ENEMY) ||
           key_has_substr(b, blen, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_STR_ENEMY_PREFIX) || key_has_substr(b, blen, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_STR_BOSS_PREFIX) ||
           key_has_substr(b, blen, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_GOOMBA);
}

static void apply_entity_block(DungeonGame *game, const char *block, size_t block_len)
{
    float px = find_float_or(block, block_len, DUNGEON_SCENE_KEY_POS_X, DUNGEON_SCENE_ZERO_F32);
    float py = find_float_or(block, block_len, DUNGEON_SCENE_KEY_POS_Y, DUNGEON_SCENE_ZERO_F32);
    float cw = find_float_or(block, block_len, DUNGEON_SCENE_KEY_COL_W, DUNGEON_SCENE_ZERO_F32);
    float ch = find_float_or(block, block_len, DUNGEON_SCENE_KEY_COL_H, DUNGEON_SCENE_ZERO_F32);
    float wx = clamp_world_coord(DUNGEON_SCENE_CENTER_X + px), wy = clamp_world_coord(DUNGEON_SCENE_CENTER_Y - py);
    if (is_player_block(block, block_len)) {
        engine_result_ignore(dungeon_player_init(&game->player, vec3_create(wx, wy, DUNGEON_SCENE_ZERO_F32)));
        game->player.health = DUNGEON_SCENE_DEFAULT_HP;
        game->player.max_health = DUNGEON_SCENE_DEFAULT_HP;
        return;
    }
    if (is_enemy_block(block, block_len)) {
        uint32_t spawn_idx = DUNGEON_SCENE_U32_ZERO;
        if (dungeon_enemy_spawn(&game->enemies, vec3_create(wx, wy, DUNGEON_SCENE_ZERO_F32), identify_enemy_type(block, block_len), &spawn_idx) == ENGINE_RESULT_OK) { game->enemies.enemies[spawn_idx].is_alive = true; }
        return;
    }
    if (key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_TRAP) || key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_SPIKE)) {
        engine_result_ignore(dungeon_trap_spawn(&game->traps, wx, wy, DUNGEON_SCENE_TRAP_DEFAULT_DMG));
        return;
    }
    uint32_t tx = DUNGEON_SCENE_U32_ZERO, ty = DUNGEON_SCENE_U32_ZERO;
    if (dungeon_matrix_world_to_tile(wx, wy, &tx, &ty) != ENGINE_RESULT_OK) { return; }
    if (key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_CHEST)) { engine_result_ignore(dungeon_matrix_set(&game->matrix, tx, ty, DUNGEON_TILE_CHEST)); }
    else if (key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_PORTAL) || key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_EXIT)) { engine_result_ignore(dungeon_matrix_set(&game->matrix, tx, ty, DUNGEON_TILE_EXIT)); }
    else if (has_key(block, block_len, DUNGEON_SCENE_KEY_WALL_HP) || key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_SECRET)) { engine_result_ignore(dungeon_matrix_set(&game->matrix, tx, ty, DUNGEON_TILE_DOOR)); }
    else if (key_has_substr(block, block_len, DUNGEON_SCENE_KEY_NAME, DUNGEON_SCENE_KEY_WALL)) {
        if (cw > DUNGEON_SCENE_ZERO_F32 && ch > DUNGEON_SCENE_ZERO_F32) { fill_world_rect(&game->matrix, wx - (cw * DUNGEON_SCENE_HALF_FACTOR), wy - (ch * DUNGEON_SCENE_HALF_FACTOR), wx + (cw * DUNGEON_SCENE_HALF_FACTOR), wy + (ch * DUNGEON_SCENE_HALF_FACTOR), DUNGEON_TILE_WALL); }
        else { engine_result_ignore(dungeon_matrix_set(&game->matrix, tx, ty, DUNGEON_TILE_WALL)); }
    }
}

static ComponentTypeId find_comp_id(const EcsWorld *ecs, const char *name)
{
    for (size_t t = DUNGEON_SCENE_ZERO_SZ; t < ecs->component_count; t += DUNGEON_SCENE_STEP_SZ) {
        if (ecs->component_registered[t] && ecs->descriptors[t].name != NULL && strcmp(ecs->descriptors[t].name, name) == (int)DUNGEON_SCENE_U32_ZERO) { return (ComponentTypeId)t; }
    }
    return ECS_INVALID_COMPONENT_TYPE_ID;
}

static void spawn_ecs_entity_block(EcsWorld *ecs, ComponentTypeId tf_t, ComponentTypeId sp_t, const char *b, size_t blen)
{
    EntityId id = {0};
    if (ecs_world_spawn(ecs, &id) != ENGINE_RESULT_OK) { return; }
    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(find_float_or(b, blen, DUNGEON_SCENE_KEY_POS_X, DUNGEON_SCENE_ZERO_F32), find_float_or(b, blen, DUNGEON_SCENE_KEY_POS_Y, DUNGEON_SCENE_ZERO_F32), find_float_or(b, blen, DUNGEON_SCENE_KEY_POS_Z, DUNGEON_SCENE_ZERO_F32));
    tf.scale = vec3_create(find_float_or(b, blen, DUNGEON_SCENE_KEY_SCALE_X, DUNGEON_SCENE_ONE_F32), find_float_or(b, blen, DUNGEON_SCENE_KEY_SCALE_Y, DUNGEON_SCENE_ONE_F32), find_float_or(b, blen, DUNGEON_SCENE_KEY_SCALE_Z, DUNGEON_SCENE_ONE_F32));
    engine_result_ignore(ecs_world_attach(ecs, id, tf_t, &tf));
    float cw = find_float_or(b, blen, DUNGEON_SCENE_KEY_COL_W, DUNGEON_SCENE_ZERO_F32), ch = find_float_or(b, blen, DUNGEON_SCENE_KEY_COL_H, DUNGEON_SCENE_ZERO_F32);
    size_t cs = DUNGEON_SCENE_ZERO_SZ, cl = DUNGEON_SCENE_ZERO_SZ;
    bool has_color = find_key(b, blen, DUNGEON_SCENE_KEY_SPRITE_COLOR, &cs, &cl) || find_key(b, blen, DUNGEON_SCENE_KEY_ALBEDO_HEX, &cs, &cl) || find_key(b, blen, DUNGEON_SCENE_KEY_MESH_TINT_HEX, &cs, &cl);
    if (sp_t != ECS_INVALID_COMPONENT_TYPE_ID) {
        Sprite2DComponent sp = {0};
        engine_result_ignore(sprite_component_init(&sp));
        sp.visible = (has_color || has_key(b, blen, DUNGEON_SCENE_KEY_TEX_PATH) || cw > DUNGEON_SCENE_ZERO_F32);
        sp.size = vec2_create(cw > DUNGEON_SCENE_ZERO_F32 ? cw : (DUNGEON_SCENE_DEFAULT_SPRITE_DIM * tf.scale.x), ch > DUNGEON_SCENE_ZERO_F32 ? ch : (DUNGEON_SCENE_DEFAULT_SPRITE_DIM * tf.scale.y));
        if (has_color && cl == DUNGEON_SCENE_HEX_COLOR_LEN && b[cs] == DUNGEON_SCENE_CHAR_HASH) {
            uint32_t r = (hex_digit_val(b[cs + DUNGEON_SCENE_U32_ONE]) * DUNGEON_SCENE_HEX_BASE) + hex_digit_val(b[cs + DUNGEON_SCENE_U32_TWO]);
            uint32_t g = (hex_digit_val(b[cs + DUNGEON_SCENE_U32_THREE]) * DUNGEON_SCENE_HEX_BASE) + hex_digit_val(b[cs + DUNGEON_SCENE_U32_FOUR]);
            uint32_t bl = (hex_digit_val(b[cs + DUNGEON_SCENE_U32_FIVE]) * DUNGEON_SCENE_HEX_BASE) + hex_digit_val(b[cs + DUNGEON_SCENE_U32_SIX]);
            sp.color_tint = vec4_create((float)r / DUNGEON_SCENE_BYTE_TO_F32, (float)g / DUNGEON_SCENE_BYTE_TO_F32, (float)bl / DUNGEON_SCENE_BYTE_TO_F32, DUNGEON_SCENE_ONE_F32);
        }
        engine_result_ignore(ecs_world_attach(ecs, id, sp_t, &sp));
    }
    ComponentTypeId rb_t = find_comp_id(ecs, DUNGEON_SCENE_COMP_RB2D);
    if (rb_t != ECS_INVALID_COMPONENT_TYPE_ID && has_key(b, blen, DUNGEON_SCENE_KEY_RB_TYPE)) {
        BodyType2D btype = key_has_substr(b, blen, DUNGEON_SCENE_KEY_RB_TYPE, DUNGEON_SCENE_VAL_DYNAMIC) ? BODY_TYPE_2D_DYNAMIC : (key_has_substr(b, blen, DUNGEON_SCENE_KEY_RB_TYPE, DUNGEON_SCENE_VAL_KINEMATIC) ? BODY_TYPE_2D_KINEMATIC : BODY_TYPE_2D_STATIC);
        float mass = find_float_or(b, blen, DUNGEON_SCENE_KEY_MASS, DUNGEON_SCENE_ONE_F32);
        bool is_plr = is_player_block(b, blen);
        RigidBody2DComponent rb = { .type = btype, .mass = mass, .inv_mass = (btype == BODY_TYPE_2D_DYNAMIC && mass > DUNGEON_SCENE_ZERO_F32) ? (DUNGEON_SCENE_ONE_F32 / mass) : DUNGEON_SCENE_ZERO_F32, .gravity_scale = find_float_or(b, blen, DUNGEON_SCENE_KEY_GRAV_SCALE, DUNGEON_SCENE_ONE_F32), .fixed_rotation = true, .is_awake = true, .is_player = is_plr, .is_enemy = !is_plr && is_enemy_block(b, blen), .entity = id };
        engine_result_ignore(ecs_world_attach(ecs, id, rb_t, &rb));
    }
    ComponentTypeId col_t = find_comp_id(ecs, DUNGEON_SCENE_COMP_COL2D);
    if (col_t != ECS_INVALID_COMPONENT_TYPE_ID && cw > DUNGEON_SCENE_ZERO_F32 && ch > DUNGEON_SCENE_ZERO_F32) {
        Collider2DComponent col = { .shape_type = key_has_substr(b, blen, DUNGEON_SCENE_KEY_COL_SHAPE, DUNGEON_SCENE_VAL_CIRCLE) ? COLLIDER_SHAPE_2D_CIRCLE : COLLIDER_SHAPE_2D_BOX, .is_trigger = key_has_substr(b, blen, DUNGEON_SCENE_KEY_IS_TRIGGER, DUNGEON_SCENE_VAL_TRUE), .radius = cw * DUNGEON_SCENE_HALF_FACTOR, .half_extents = vec2_create(cw * DUNGEON_SCENE_HALF_FACTOR, ch * DUNGEON_SCENE_HALF_FACTOR) };
        engine_result_ignore(ecs_world_attach(ecs, id, col_t, &col));
    }
    ComponentTypeId cam_t = find_comp_id(ecs, DUNGEON_SCENE_COMP_CAMERA);
    if (cam_t != ECS_INVALID_COMPONENT_TYPE_ID && has_key(b, blen, DUNGEON_SCENE_KEY_CAM_PROJ)) {
        float fov = find_float_or(b, blen, DUNGEON_SCENE_KEY_CAM_FOV, CAMERA_DEFAULT_FOV_Y_DEGREES);
        CameraComponent cam = { .projection_type = key_has_substr(b, blen, DUNGEON_SCENE_KEY_CAM_PROJ, DUNGEON_SCENE_VAL_PERSPECTIVE) ? CAMERA_PROJECTION_PERSPECTIVE : CAMERA_PROJECTION_ORTHOGRAPHIC, .fov_y_degrees = fov, .ortho_size = fov, .aspect_ratio = CAMERA_DEFAULT_ASPECT_RATIO, .near_clip = CAMERA_DEFAULT_NEAR_CLIP, .far_clip = CAMERA_DEFAULT_FAR_CLIP, .is_active = true };
        engine_result_ignore(ecs_world_attach(ecs, id, cam_t, &cam));
    }
}

static void iterate_entity_blocks(const char *json_text, size_t text_length, DungeonGame *game, EcsWorld *ecs, ComponentTypeId tf_t, ComponentTypeId sp_t)
{
    size_t idx = DUNGEON_SCENE_ZERO_SZ;
    while (idx < text_length && json_text[idx] != DUNGEON_SCENE_CHAR_BRACKET_OPEN) { idx += DUNGEON_SCENE_STEP_SZ; }
    for (idx += DUNGEON_SCENE_STEP_SZ; idx < text_length && json_text[idx] != DUNGEON_SCENE_CHAR_BRACKET_CLOSE; idx += DUNGEON_SCENE_STEP_SZ) {
        if (json_text[idx] != DUNGEON_SCENE_CHAR_BRACE_OPEN) { continue; }
        size_t bstart = idx, depth = (size_t)DUNGEON_SCENE_U32_ONE;
        for (idx += DUNGEON_SCENE_STEP_SZ; idx < text_length && depth > DUNGEON_SCENE_ZERO_SZ; idx += DUNGEON_SCENE_STEP_SZ) {
            if (json_text[idx] == DUNGEON_SCENE_CHAR_BRACE_OPEN) { depth += DUNGEON_SCENE_STEP_SZ; }
            else if (json_text[idx] == DUNGEON_SCENE_CHAR_BRACE_CLOSE) { depth -= DUNGEON_SCENE_STEP_SZ; }
        }
        if (depth == DUNGEON_SCENE_ZERO_SZ) {
            if (game != NULL) { apply_entity_block(game, json_text + bstart, idx - bstart); }
            if (ecs != NULL) { spawn_ecs_entity_block(ecs, tf_t, sp_t, json_text + bstart, idx - bstart); }
            idx -= DUNGEON_SCENE_STEP_SZ;
        }
    }
}

EngineResult dungeon_scene_bridge_apply_text(DungeonGame *game, const char *json_text, size_t text_length)
{
    if (game == NULL || json_text == NULL || text_length == DUNGEON_SCENE_ZERO_SZ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (slice_contains(json_text, text_length, DUNGEON_SCENE_VAL_DUNGEON_LOWER) || slice_contains(json_text, text_length, DUNGEON_SCENE_KEY_TILEMAP)) { return dungeon_game_restart(game, game->playthrough_seed); }
    engine_result_ignore(dungeon_matrix_clear(&game->matrix, DUNGEON_TILE_WALL));
    fill_world_rect(&game->matrix, DUNGEON_SCENE_CENTER_X - DUNGEON_SCENE_ROOM_HALF_W, DUNGEON_SCENE_CENTER_Y - DUNGEON_SCENE_ROOM_HALF_H, DUNGEON_SCENE_CENTER_X + DUNGEON_SCENE_ROOM_HALF_W, DUNGEON_SCENE_CENTER_Y + DUNGEON_SCENE_ROOM_HALF_H, DUNGEON_TILE_FLOOR);
    engine_result_ignore(dungeon_enemy_pool_init(&game->enemies));
    engine_result_ignore(dungeon_trap_pool_init(&game->traps));
    iterate_entity_blocks(json_text, text_length, game, NULL, ECS_INVALID_COMPONENT_TYPE_ID, ECS_INVALID_COMPONENT_TYPE_ID);
    uint32_t ptx = DUNGEON_SCENE_U32_ZERO, pty = DUNGEON_SCENE_U32_ZERO;
    if (dungeon_matrix_world_to_tile(game->player.position.x, game->player.position.y, &ptx, &pty) == ENGINE_RESULT_OK) {
        engine_result_ignore(dungeon_minimap_init(&game->minimap, DUNGEON_MINIMAP_OFFSET_X, DUNGEON_MINIMAP_OFFSET_Y, DUNGEON_MINIMAP_PIXEL_SIZE));
        engine_result_ignore(dungeon_minimap_reveal_around(&game->minimap, ptx, pty, DUNGEON_SCENE_REVEAL_RADIUS));
    }
    game->state = DUNGEON_STATE_PLAYING;
    return ENGINE_RESULT_OK;
}

bool dungeon_scene_bridge_is_external_scene(const char *json_text, size_t text_length)
{
    if (json_text == NULL || text_length == DUNGEON_SCENE_ZERO_SZ) { return false; }
    return slice_contains(json_text, text_length, DUNGEON_SCENE_VAL_FPS3D) || slice_contains(json_text, text_length, DUNGEON_SCENE_KEY_HOSPITAL) || slice_contains(json_text, text_length, DUNGEON_SCENE_KEY_FPSPLAYER);
}

EngineResult dungeon_scene_bridge_populate_ecs(EcsWorld *ecs, ComponentTypeId transform_type, ComponentTypeId sprite_type, const char *json_text, size_t text_length, bool *out_is_dungeon_scene)
{
    if (ecs == NULL || json_text == NULL || text_length == DUNGEON_SCENE_ZERO_SZ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (out_is_dungeon_scene != NULL) { *out_is_dungeon_scene = slice_contains(json_text, text_length, DUNGEON_SCENE_VAL_DUNGEON_LOWER) || slice_contains(json_text, text_length, DUNGEON_SCENE_VAL_DUNGEON_UPPER) || slice_contains(json_text, text_length, DUNGEON_SCENE_KEY_PORTAL); }
    iterate_entity_blocks(json_text, text_length, NULL, ecs, transform_type, sprite_type);
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_scene_bridge_load_ecs_vfs(EcsWorld *ecs, ComponentTypeId transform_type, ComponentTypeId sprite_type, DungeonGame *optional_dungeon, const VfsContext *vfs, StringView uri, Allocator *scratch_allocator, bool *out_is_dungeon_scene)
{
    if (ecs == NULL || vfs == NULL || scratch_allocator == NULL || uri.length_bytes == DUNGEON_SCENE_ZERO_SZ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint8_t *buffer = NULL;
    size_t size = DUNGEON_SCENE_ZERO_SZ;
    EngineResult res = vfs_context_read_entire_file(vfs, uri, scratch_allocator, &buffer, &size);
    if (res != ENGINE_RESULT_OK || buffer == NULL || size == DUNGEON_SCENE_ZERO_SZ) { return res; }
    bool is_dungeon = false;
    res = dungeon_scene_bridge_populate_ecs(ecs, transform_type, sprite_type, (const char *)buffer, size, &is_dungeon);
    if (res == ENGINE_RESULT_OK && optional_dungeon != NULL && is_dungeon) { engine_result_ignore(dungeon_scene_bridge_apply_text(optional_dungeon, (const char *)buffer, size)); }
    if (out_is_dungeon_scene != NULL) { *out_is_dungeon_scene = is_dungeon; }
    engine_result_ignore(allocator_free(scratch_allocator, buffer, size));
    return res;
}

EngineResult dungeon_scene_bridge_load_vfs(DungeonGame *game, const VfsContext *vfs, StringView uri, Allocator *scratch_allocator)
{
    if (game == NULL || vfs == NULL || scratch_allocator == NULL || uri.length_bytes == DUNGEON_SCENE_ZERO_SZ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint8_t *buffer = NULL;
    size_t size = DUNGEON_SCENE_ZERO_SZ;
    EngineResult res = vfs_context_read_entire_file(vfs, uri, scratch_allocator, &buffer, &size);
    if (res != ENGINE_RESULT_OK || buffer == NULL || size == DUNGEON_SCENE_ZERO_SZ) { return res; }
    res = dungeon_scene_bridge_apply_text(game, (const char *)buffer, size);
    engine_result_ignore(allocator_free(scratch_allocator, buffer, size));
    return res;
}
