#include "scene/scene_json_loader.h"
#include <string.h>
#include "core/core_defs.h"
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"

static bool slice_contains(const char *slice, size_t slice_len, const char *needle)
{
    if (slice == NULL || needle == NULL) { return false; }
    size_t nlen = strlen(needle);
    if (nlen == SCENE_JSON_ZERO_SZ || slice_len < nlen) { return false; }
    for (size_t i = SCENE_JSON_ZERO_SZ; i + nlen <= slice_len; i += SCENE_JSON_STEP_SZ) {
        if (strncmp(slice + i, needle, nlen) == (int)SCENE_JSON_U32_ZERO) { return true; }
    }
    return false;
}

static float parse_float_val(const char *str, size_t len)
{
    if (str == NULL || len == SCENE_JSON_ZERO_SZ) { return SCENE_JSON_ZERO_F32; }
    bool neg = (str[SCENE_JSON_ZERO_SZ] == SCENE_JSON_CHAR_MINUS);
    size_t idx = neg ? SCENE_JSON_STEP_SZ : SCENE_JSON_ZERO_SZ;
    float val = SCENE_JSON_ZERO_F32;
    while (idx < len && str[idx] >= SCENE_JSON_CHAR_ZERO && str[idx] <= SCENE_JSON_CHAR_NINE) {
        val = (val * SCENE_JSON_DECIMAL_BASE) + (float)(str[idx] - SCENE_JSON_CHAR_ZERO);
        idx += SCENE_JSON_STEP_SZ;
    }
    if (idx < len && str[idx] == SCENE_JSON_CHAR_DOT) {
        idx += SCENE_JSON_STEP_SZ;
        float div = SCENE_JSON_DECIMAL_BASE;
        while (idx < len && str[idx] >= SCENE_JSON_CHAR_ZERO && str[idx] <= SCENE_JSON_CHAR_NINE) {
            val += (float)(str[idx] - SCENE_JSON_CHAR_ZERO) / div;
            div *= SCENE_JSON_DECIMAL_BASE;
            idx += SCENE_JSON_STEP_SZ;
        }
    }
    return neg ? -val : val;
}

static uint32_t hex_digit_val(char c)
{
    if (c >= SCENE_JSON_CHAR_ZERO && c <= SCENE_JSON_CHAR_NINE) { return (uint32_t)(c - SCENE_JSON_CHAR_ZERO); }
    if (c >= SCENE_JSON_CHAR_HEX_A_UPPER && c <= SCENE_JSON_CHAR_HEX_F_UPPER) { return (uint32_t)(c - SCENE_JSON_CHAR_HEX_A_UPPER) + SCENE_JSON_HEX_OFFSET; }
    if (c >= SCENE_JSON_CHAR_HEX_A_LOWER && c <= SCENE_JSON_CHAR_HEX_F_LOWER) { return (uint32_t)(c - SCENE_JSON_CHAR_HEX_A_LOWER) + SCENE_JSON_HEX_OFFSET; }
    return SCENE_JSON_U32_ZERO;
}

static bool find_key(const char *block, size_t block_len, const char *key, size_t *out_start, size_t *out_len)
{
    size_t klen = strlen(key);
    for (size_t i = SCENE_JSON_ZERO_SZ; i + klen + SCENE_JSON_U32_THREE < block_len; i += SCENE_JSON_STEP_SZ) {
        if (block[i] != SCENE_JSON_CHAR_QUOTE || strncmp(block + i + SCENE_JSON_U32_ONE, key, klen) != (int)SCENE_JSON_U32_ZERO || block[i + SCENE_JSON_U32_ONE + klen] != SCENE_JSON_CHAR_QUOTE) { continue; }
        size_t p = i + SCENE_JSON_U32_ONE + klen + SCENE_JSON_U32_ONE;
        while (p < block_len && (block[p] == SCENE_JSON_CHAR_SPACE || block[p] == SCENE_JSON_CHAR_COLON)) { p += SCENE_JSON_STEP_SZ; }
        if (p >= block_len) { return false; }
        if (block[p] == SCENE_JSON_CHAR_QUOTE) {
            p += SCENE_JSON_STEP_SZ;
            *out_start = p;
            while (p < block_len && block[p] != SCENE_JSON_CHAR_QUOTE) { p += SCENE_JSON_STEP_SZ; }
            *out_len = p - *out_start;
            return true;
        }
        *out_start = p;
        while (p < block_len && block[p] != SCENE_JSON_CHAR_COMMA && block[p] != SCENE_JSON_CHAR_BRACE_CLOSE && block[p] != SCENE_JSON_CHAR_SPACE) { p += SCENE_JSON_STEP_SZ; }
        if ((p - *out_start) == SCENE_JSON_NULL_LEN && strncmp(block + *out_start, SCENE_JSON_STR_NULL, SCENE_JSON_NULL_LEN) == (int)SCENE_JSON_U32_ZERO) { return false; }
        *out_len = p - *out_start;
        return true;
    }
    return false;
}

static bool has_key(const char *block, size_t block_len, const char *key)
{
    size_t s = SCENE_JSON_ZERO_SZ, l = SCENE_JSON_ZERO_SZ;
    return find_key(block, block_len, key, &s, &l) && (l > SCENE_JSON_ZERO_SZ);
}

static float find_float_or(const char *block, size_t block_len, const char *key, float fallback)
{
    size_t s = SCENE_JSON_ZERO_SZ, l = SCENE_JSON_ZERO_SZ;
    return find_key(block, block_len, key, &s, &l) ? parse_float_val(block + s, l) : fallback;
}

static bool key_has_substr(const char *block, size_t block_len, const char *key, const char *needle)
{
    size_t s = SCENE_JSON_ZERO_SZ, l = SCENE_JSON_ZERO_SZ;
    return find_key(block, block_len, key, &s, &l) && slice_contains(block + s, l, needle);
}

static ComponentTypeId find_comp_id(const EcsWorld *ecs, const char *name)
{
    for (size_t t = SCENE_JSON_ZERO_SZ; t < ecs->component_count; t += SCENE_JSON_STEP_SZ) {
        if (ecs->component_registered[t] && ecs->descriptors[t].name != NULL && strcmp(ecs->descriptors[t].name, name) == (int)SCENE_JSON_U32_ZERO) { return (ComponentTypeId)t; }
    }
    return ECS_INVALID_COMPONENT_TYPE_ID;
}

static void spawn_ecs_entity_block(EcsWorld *ecs, ComponentTypeId tf_t, ComponentTypeId sp_t, const char *b, size_t blen)
{
    EntityId id = {0};
    if (ecs_world_spawn(ecs, &id) != ENGINE_RESULT_OK) { return; }
    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(find_float_or(b, blen, SCENE_JSON_KEY_POS_X, SCENE_JSON_ZERO_F32), find_float_or(b, blen, SCENE_JSON_KEY_POS_Y, SCENE_JSON_ZERO_F32), find_float_or(b, blen, SCENE_JSON_KEY_POS_Z, SCENE_JSON_ZERO_F32));
    tf.scale = vec3_create(find_float_or(b, blen, SCENE_JSON_KEY_SCALE_X, SCENE_JSON_ONE_F32), find_float_or(b, blen, SCENE_JSON_KEY_SCALE_Y, SCENE_JSON_ONE_F32), find_float_or(b, blen, SCENE_JSON_KEY_SCALE_Z, SCENE_JSON_ONE_F32));
    engine_result_ignore(ecs_world_attach(ecs, id, tf_t, &tf));
    float cw = find_float_or(b, blen, SCENE_JSON_KEY_COL_W, SCENE_JSON_ZERO_F32), ch = find_float_or(b, blen, SCENE_JSON_KEY_COL_H, SCENE_JSON_ZERO_F32);
    size_t cs = SCENE_JSON_ZERO_SZ, cl = SCENE_JSON_ZERO_SZ;
    bool has_color = find_key(b, blen, SCENE_JSON_KEY_SPRITE_COLOR, &cs, &cl) || find_key(b, blen, SCENE_JSON_KEY_ALBEDO_HEX, &cs, &cl) || find_key(b, blen, SCENE_JSON_KEY_MESH_TINT_HEX, &cs, &cl);
    if (sp_t != ECS_INVALID_COMPONENT_TYPE_ID) {
        Sprite2DComponent sp = {0};
        engine_result_ignore(sprite_component_init(&sp));
        sp.visible = (has_color || has_key(b, blen, SCENE_JSON_KEY_TEX_PATH) || cw > SCENE_JSON_ZERO_F32);
        sp.size = vec2_create(cw > SCENE_JSON_ZERO_F32 ? cw : (SCENE_JSON_DEFAULT_SPRITE_DIM * tf.scale.x), ch > SCENE_JSON_ZERO_F32 ? ch : (SCENE_JSON_DEFAULT_SPRITE_DIM * tf.scale.y));
        if (has_color && cl == SCENE_JSON_HEX_COLOR_LEN && b[cs] == SCENE_JSON_CHAR_HASH) {
            uint32_t r = (hex_digit_val(b[cs + SCENE_JSON_U32_ONE]) * SCENE_JSON_HEX_BASE) + hex_digit_val(b[cs + SCENE_JSON_U32_TWO]);
            uint32_t g = (hex_digit_val(b[cs + SCENE_JSON_U32_THREE]) * SCENE_JSON_HEX_BASE) + hex_digit_val(b[cs + SCENE_JSON_U32_FOUR]);
            uint32_t bl = (hex_digit_val(b[cs + SCENE_JSON_U32_FIVE]) * SCENE_JSON_HEX_BASE) + hex_digit_val(b[cs + SCENE_JSON_U32_SIX]);
            sp.color_tint = vec4_create((float)r / SCENE_JSON_BYTE_TO_F32, (float)g / SCENE_JSON_BYTE_TO_F32, (float)bl / SCENE_JSON_BYTE_TO_F32, SCENE_JSON_ONE_F32);
        }
        engine_result_ignore(ecs_world_attach(ecs, id, sp_t, &sp));
    }
    ComponentTypeId rb_t = find_comp_id(ecs, SCENE_JSON_COMP_RB2D);
    if (rb_t != ECS_INVALID_COMPONENT_TYPE_ID && has_key(b, blen, SCENE_JSON_KEY_RB_TYPE)) {
        BodyType2D btype = key_has_substr(b, blen, SCENE_JSON_KEY_RB_TYPE, SCENE_JSON_VAL_DYNAMIC) ? BODY_TYPE_2D_DYNAMIC : (key_has_substr(b, blen, SCENE_JSON_KEY_RB_TYPE, SCENE_JSON_VAL_KINEMATIC) ? BODY_TYPE_2D_KINEMATIC : BODY_TYPE_2D_STATIC);
        float mass = find_float_or(b, blen, SCENE_JSON_KEY_MASS, SCENE_JSON_ONE_F32);
        bool is_plr = key_has_substr(b, blen, SCENE_JSON_KEY_TAG, SCENE_JSON_VAL_PLAYER) || key_has_substr(b, blen, SCENE_JSON_KEY_NAME, SCENE_JSON_VAL_HERO);
        RigidBody2DComponent rb = { .type = btype, .mass = mass, .inv_mass = (btype == BODY_TYPE_2D_DYNAMIC && mass > SCENE_JSON_ZERO_F32) ? (SCENE_JSON_ONE_F32 / mass) : SCENE_JSON_ZERO_F32, .gravity_scale = find_float_or(b, blen, SCENE_JSON_KEY_GRAV_SCALE, SCENE_JSON_ONE_F32), .fixed_rotation = true, .is_awake = true, .is_player = is_plr, .is_enemy = !is_plr && key_has_substr(b, blen, SCENE_JSON_KEY_TAG, SCENE_JSON_VAL_ENEMY), .entity = id };
        engine_result_ignore(ecs_world_attach(ecs, id, rb_t, &rb));
    }
    ComponentTypeId col_t = find_comp_id(ecs, SCENE_JSON_COMP_COL2D);
    if (col_t != ECS_INVALID_COMPONENT_TYPE_ID && cw > SCENE_JSON_ZERO_F32 && ch > SCENE_JSON_ZERO_F32) {
        Collider2DComponent col = { .shape_type = key_has_substr(b, blen, SCENE_JSON_KEY_COL_SHAPE, SCENE_JSON_VAL_CIRCLE) ? COLLIDER_SHAPE_2D_CIRCLE : COLLIDER_SHAPE_2D_BOX, .is_trigger = key_has_substr(b, blen, SCENE_JSON_KEY_IS_TRIGGER, SCENE_JSON_VAL_TRUE), .radius = cw * SCENE_JSON_HALF_FACTOR, .half_extents = vec2_create(cw * SCENE_JSON_HALF_FACTOR, ch * SCENE_JSON_HALF_FACTOR) };
        engine_result_ignore(ecs_world_attach(ecs, id, col_t, &col));
    }
    ComponentTypeId cam_t = find_comp_id(ecs, SCENE_JSON_COMP_CAMERA);
    if (cam_t != ECS_INVALID_COMPONENT_TYPE_ID && has_key(b, blen, SCENE_JSON_KEY_CAM_PROJ)) {
        float fov = find_float_or(b, blen, SCENE_JSON_KEY_CAM_FOV, CAMERA_DEFAULT_FOV_Y_DEGREES);
        CameraComponent cam = { .projection_type = key_has_substr(b, blen, SCENE_JSON_KEY_CAM_PROJ, SCENE_JSON_VAL_PERSPECTIVE) ? CAMERA_PROJECTION_PERSPECTIVE : CAMERA_PROJECTION_ORTHOGRAPHIC, .fov_y_degrees = fov, .ortho_size = fov, .aspect_ratio = CAMERA_DEFAULT_ASPECT_RATIO, .near_clip = CAMERA_DEFAULT_NEAR_CLIP, .far_clip = CAMERA_DEFAULT_FAR_CLIP, .is_active = true };
        engine_result_ignore(ecs_world_attach(ecs, id, cam_t, &cam));
    }
}

EngineResult scene_json_loader_populate_ecs(EcsWorld *ecs, ComponentTypeId transform_type, ComponentTypeId sprite_type, const char *json_text, size_t text_length)
{
    if (ecs == NULL || json_text == NULL || text_length == SCENE_JSON_ZERO_SZ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    size_t idx = SCENE_JSON_ZERO_SZ;
    while (idx < text_length && json_text[idx] != SCENE_JSON_CHAR_BRACKET_OPEN) { idx += SCENE_JSON_STEP_SZ; }
    for (idx += SCENE_JSON_STEP_SZ; idx < text_length && json_text[idx] != SCENE_JSON_CHAR_BRACKET_CLOSE; idx += SCENE_JSON_STEP_SZ) {
        if (json_text[idx] != SCENE_JSON_CHAR_BRACE_OPEN) { continue; }
        size_t bstart = idx, depth = (size_t)SCENE_JSON_U32_ONE;
        for (idx += SCENE_JSON_STEP_SZ; idx < text_length && depth > SCENE_JSON_ZERO_SZ; idx += SCENE_JSON_STEP_SZ) {
            if (json_text[idx] == SCENE_JSON_CHAR_BRACE_OPEN) { depth += SCENE_JSON_STEP_SZ; }
            else if (json_text[idx] == SCENE_JSON_CHAR_BRACE_CLOSE) { depth -= SCENE_JSON_STEP_SZ; }
        }
        if (depth == SCENE_JSON_ZERO_SZ) {
            spawn_ecs_entity_block(ecs, transform_type, sprite_type, json_text + bstart, idx - bstart);
            idx -= SCENE_JSON_STEP_SZ;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult scene_json_loader_load_vfs(EcsWorld *ecs, ComponentTypeId transform_type, ComponentTypeId sprite_type, const VfsContext *vfs, StringView uri, Allocator *scratch_allocator)
{
    if (ecs == NULL || vfs == NULL || scratch_allocator == NULL || uri.length_bytes == SCENE_JSON_ZERO_SZ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint8_t *buffer = NULL;
    size_t size = SCENE_JSON_ZERO_SZ;
    EngineResult res = vfs_context_read_entire_file(vfs, uri, scratch_allocator, &buffer, &size);
    if (res != ENGINE_RESULT_OK || buffer == NULL || size == SCENE_JSON_ZERO_SZ) { return res; }
    res = scene_json_loader_populate_ecs(ecs, transform_type, sprite_type, (const char *)buffer, size);
    engine_result_ignore(allocator_free(scratch_allocator, buffer, size));
    return res;
}
