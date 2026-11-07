#include "scene/scene_json_loader.h"
#include <string.h>
#include "core/core_defs.h"
#include "math/quat.h"
#include "math/scalar_ops.h"
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"
#include "scene/scene_hierarchy.h"
#include "scene/scene_json_reader.h"

static uint32_t hex_digit_val(char c)
{
    if (c >= SCENE_JSON_CHAR_ZERO && c <= SCENE_JSON_CHAR_NINE) { return (uint32_t)(c - SCENE_JSON_CHAR_ZERO); }
    if (c >= SCENE_JSON_CHAR_HEX_A_UPPER && c <= SCENE_JSON_CHAR_HEX_F_UPPER) { return (uint32_t)(c - SCENE_JSON_CHAR_HEX_A_UPPER) + SCENE_JSON_HEX_OFFSET; }
    if (c >= SCENE_JSON_CHAR_HEX_A_LOWER && c <= SCENE_JSON_CHAR_HEX_F_LOWER) { return (uint32_t)(c - SCENE_JSON_CHAR_HEX_A_LOWER) + SCENE_JSON_HEX_OFFSET; }
    return SCENE_JSON_U32_ZERO;
}

static bool has_key(const char *block, size_t block_len, const char *key)
{
    size_t s = SCENE_JSON_ZERO_SZ, l = SCENE_JSON_ZERO_SZ;
    return scene_json_find_value_offsets(block, block_len, key, &s, &l) && (l > SCENE_JSON_ZERO_SZ);
}

static float find_float_or(const char *block, size_t block_len, const char *key, float fallback)
{
    return scene_json_find_f32_or(block, block_len, key, fallback);
}

static bool key_has_substr(const char *block, size_t block_len, const char *key, const char *needle)
{
    size_t s = SCENE_JSON_ZERO_SZ, l = SCENE_JSON_ZERO_SZ;
    return scene_json_find_value_offsets(block, block_len, key, &s, &l) && scene_json_slice_contains((SceneJsonSlice){ block + s, l }, needle);
}

static ComponentTypeId find_comp_id(const EcsWorld *ecs, const char *name)
{
    for (size_t t = SCENE_JSON_ZERO_SZ; t < ecs->component_count; t += SCENE_JSON_STEP_SZ) {
        if (ecs->component_registered[t] && ecs->descriptors[t].name != NULL && strcmp(ecs->descriptors[t].name, name) == (int)SCENE_JSON_U32_ZERO) { return (ComponentTypeId)t; }
    }
    return ECS_INVALID_COMPONENT_TYPE_ID;
}

static EngineResult populate_entity_array(EcsWorld *ecs, ComponentTypeId tf_t, ComponentTypeId sp_t, SceneJsonSlice array, const Transform3D *parent);

static EngineResult spawn_ecs_entity_block(EcsWorld *ecs, ComponentTypeId tf_t, ComponentTypeId sp_t, SceneJsonSlice object, const Transform3D *parent)
{
    const char *b = object.data;
    size_t blen = object.length;
    EntityId id = {0};
    EngineResult result = ecs_world_spawn(ecs, &id);
    if (result != ENGINE_RESULT_OK) { return result; }
    Transform3D local = transform3d_identity();
    local.position = vec3_create(find_float_or(b, blen, SCENE_JSON_KEY_POS_X, SCENE_JSON_ZERO_F32), find_float_or(b, blen, SCENE_JSON_KEY_POS_Y, SCENE_JSON_ZERO_F32), find_float_or(b, blen, SCENE_JSON_KEY_POS_Z, SCENE_JSON_ZERO_F32));
    Vec3 rotation = vec3_create(find_float_or(b, blen, SCENE_JSON_KEY_ROT_X, SCENE_JSON_ZERO_F32), find_float_or(b, blen, SCENE_JSON_KEY_ROT_Y, SCENE_JSON_ZERO_F32), find_float_or(b, blen, SCENE_JSON_KEY_ROT_Z, SCENE_JSON_ZERO_F32));
    local.rotation = quat_from_euler(math_deg_to_rad_f32(rotation.x), math_deg_to_rad_f32(rotation.y), math_deg_to_rad_f32(rotation.z));
    local.scale = vec3_create(find_float_or(b, blen, SCENE_JSON_KEY_SCALE_X, SCENE_JSON_ONE_F32), find_float_or(b, blen, SCENE_JSON_KEY_SCALE_Y, SCENE_JSON_ONE_F32), find_float_or(b, blen, SCENE_JSON_KEY_SCALE_Z, SCENE_JSON_ONE_F32));
    Transform3D tf = transform3d_combine(parent, &local);
    result = ecs_world_attach(ecs, id, tf_t, &tf);
    if (result != ENGINE_RESULT_OK) { engine_result_ignore(ecs_world_despawn(ecs, id)); return result; }
    float cw = find_float_or(b, blen, SCENE_JSON_KEY_COL_W, SCENE_JSON_ZERO_F32), ch = find_float_or(b, blen, SCENE_JSON_KEY_COL_H, SCENE_JSON_ZERO_F32);
    size_t cs = SCENE_JSON_ZERO_SZ, cl = SCENE_JSON_ZERO_SZ;
    bool has_color = scene_json_find_value_offsets(b, blen, SCENE_JSON_KEY_SPRITE_COLOR, &cs, &cl) || scene_json_find_value_offsets(b, blen, SCENE_JSON_KEY_ALBEDO_HEX, &cs, &cl) || scene_json_find_value_offsets(b, blen, SCENE_JSON_KEY_MESH_TINT_HEX, &cs, &cl);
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
        result = ecs_world_attach(ecs, id, sp_t, &sp);
    }
    ComponentTypeId rb_t = find_comp_id(ecs, SCENE_JSON_COMP_RB2D);
    if (rb_t != ECS_INVALID_COMPONENT_TYPE_ID && has_key(b, blen, SCENE_JSON_KEY_RB_TYPE)) {
        BodyType2D btype = key_has_substr(b, blen, SCENE_JSON_KEY_RB_TYPE, SCENE_JSON_VAL_DYNAMIC) ? BODY_TYPE_2D_DYNAMIC : (key_has_substr(b, blen, SCENE_JSON_KEY_RB_TYPE, SCENE_JSON_VAL_KINEMATIC) ? BODY_TYPE_2D_KINEMATIC : BODY_TYPE_2D_STATIC);
        float mass = find_float_or(b, blen, SCENE_JSON_KEY_MASS, SCENE_JSON_ONE_F32);
        bool is_plr = key_has_substr(b, blen, SCENE_JSON_KEY_TAG, SCENE_JSON_VAL_PLAYER) || key_has_substr(b, blen, SCENE_JSON_KEY_NAME, SCENE_JSON_VAL_HERO);
        RigidBody2DComponent rb = { .type = btype, .mass = mass, .inv_mass = (btype == BODY_TYPE_2D_DYNAMIC && mass > SCENE_JSON_ZERO_F32) ? (SCENE_JSON_ONE_F32 / mass) : SCENE_JSON_ZERO_F32, .gravity_scale = find_float_or(b, blen, SCENE_JSON_KEY_GRAV_SCALE, SCENE_JSON_ONE_F32), .fixed_rotation = true, .is_awake = true, .is_player = is_plr, .is_enemy = !is_plr && key_has_substr(b, blen, SCENE_JSON_KEY_TAG, SCENE_JSON_VAL_ENEMY), .entity = id };
        if (result == ENGINE_RESULT_OK) { result = ecs_world_attach(ecs, id, rb_t, &rb); }
    }
    ComponentTypeId col_t = find_comp_id(ecs, SCENE_JSON_COMP_COL2D);
    if (col_t != ECS_INVALID_COMPONENT_TYPE_ID && cw > SCENE_JSON_ZERO_F32 && ch > SCENE_JSON_ZERO_F32) {
        Collider2DComponent col = { .shape_type = key_has_substr(b, blen, SCENE_JSON_KEY_COL_SHAPE, SCENE_JSON_VAL_CIRCLE) ? COLLIDER_SHAPE_2D_CIRCLE : COLLIDER_SHAPE_2D_BOX, .is_trigger = key_has_substr(b, blen, SCENE_JSON_KEY_IS_TRIGGER, SCENE_JSON_VAL_TRUE), .radius = cw * SCENE_JSON_HALF_FACTOR, .half_extents = vec2_create(cw * SCENE_JSON_HALF_FACTOR, ch * SCENE_JSON_HALF_FACTOR) };
        if (result == ENGINE_RESULT_OK) { result = ecs_world_attach(ecs, id, col_t, &col); }
    }
    ComponentTypeId cam_t = find_comp_id(ecs, SCENE_JSON_COMP_CAMERA);
    if (cam_t != ECS_INVALID_COMPONENT_TYPE_ID && has_key(b, blen, SCENE_JSON_KEY_CAM_PROJ)) {
        float fov = find_float_or(b, blen, SCENE_JSON_KEY_CAM_FOV, CAMERA_DEFAULT_FOV_Y_DEGREES);
        CameraComponent cam = { .projection_type = key_has_substr(b, blen, SCENE_JSON_KEY_CAM_PROJ, SCENE_JSON_VAL_PERSPECTIVE) ? CAMERA_PROJECTION_PERSPECTIVE : CAMERA_PROJECTION_ORTHOGRAPHIC, .fov_y_degrees = fov, .ortho_size = fov, .aspect_ratio = CAMERA_DEFAULT_ASPECT_RATIO, .near_clip = CAMERA_DEFAULT_NEAR_CLIP, .far_clip = CAMERA_DEFAULT_FAR_CLIP, .is_active = true };
        if (result == ENGINE_RESULT_OK) { result = ecs_world_attach(ecs, id, cam_t, &cam); }
    }
    SceneJsonSlice children = {0};
    if (result == ENGINE_RESULT_OK && scene_json_find_array(object, SCENE_JSON_KEY_CHILDREN, &children)) { result = populate_entity_array(ecs, tf_t, sp_t, children, &tf); }
    return result;
}

static EngineResult populate_entity_array(EcsWorld *ecs, ComponentTypeId tf_t, ComponentTypeId sp_t, SceneJsonSlice array, const Transform3D *parent)
{
    size_t cursor = SCENE_JSON_ZERO_SZ;
    SceneJsonSlice object = {0};
    EngineResult result = scene_json_next_object(array, &cursor, &object);
    while (result == ENGINE_RESULT_OK) {
        EngineResult entity_result = spawn_ecs_entity_block(ecs, tf_t, sp_t, object, parent);
        if (entity_result != ENGINE_RESULT_OK) { return entity_result; }
        result = scene_json_next_object(array, &cursor, &object);
    }
    return result == ENGINE_RESULT_ERR_NOT_FOUND ? ENGINE_RESULT_OK : result;
}

EngineResult scene_json_loader_populate_ecs(EcsWorld *ecs, ComponentTypeId transform_type, ComponentTypeId sprite_type, const char *json_text, size_t text_length)
{
    if (ecs == NULL || json_text == NULL || text_length == SCENE_JSON_ZERO_SZ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    SceneJsonSlice root = { json_text, text_length }, entities = {0};
    if (!scene_json_find_array(root, SCENE_JSON_KEY_ENTITIES_UPPER, &entities) && !scene_json_find_array(root, SCENE_JSON_KEY_ENTITIES_LOWER, &entities)) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    Transform3D root_transform = transform3d_identity();
    return populate_entity_array(ecs, transform_type, sprite_type, entities, &root_transform);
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

static void attach_reflected_canonical_comp(
    EcsWorld *ecs, EntityId e, const PropertyReflectionRegistry *refl,
    const ComponentReflectionDesc *desc, const char *type_name, SceneJsonSlice comp_obj)
{
    ComponentTypeId comp_id = (refl != NULL) ? property_reflection_find_type_id_by_name(refl, type_name) : ECS_INVALID_COMPONENT_TYPE_ID;
    if (comp_id == ECS_INVALID_COMPONENT_TYPE_ID) { comp_id = find_comp_id(ecs, type_name); }
    if (comp_id == ECS_INVALID_COMPONENT_TYPE_ID || desc->component_size_bytes == SCENE_JSON_ZERO_SZ ||
        desc->component_size_bytes > SCENE_SCRATCH_PAYLOAD_SIZE) { return; }
    uint8_t comp_buf[SCENE_SCRATCH_PAYLOAD_SIZE] = {0};
    SceneJsonSlice data_s = comp_obj;
    if (!scene_json_find_value(comp_obj, SCENE_JSON_KEY_DATA, &data_s)) { data_s = comp_obj; }
    if (strcmp(type_name, SCENE_COMPONENT_TRANSFORM3D_NAME) == (int)SCENE_JSON_U32_ZERO && desc->component_size_bytes == sizeof(Transform3D)) {
        Transform3D tf = transform3d_identity();
        tf.position = vec3_create(find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_POS_X, SCENE_JSON_ZERO_F32),
            find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_POS_Y, SCENE_JSON_ZERO_F32),
            find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_POS_Z, SCENE_JSON_ZERO_F32));
        Vec3 rot = vec3_create(find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_ROT_X, SCENE_JSON_ZERO_F32),
            find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_ROT_Y, SCENE_JSON_ZERO_F32),
            find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_ROT_Z, SCENE_JSON_ZERO_F32));
        tf.rotation = quat_from_euler(math_deg_to_rad_f32(rot.x), math_deg_to_rad_f32(rot.y), math_deg_to_rad_f32(rot.z));
        tf.scale = vec3_create(find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_SCALE_X, SCENE_JSON_ONE_F32),
            find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_SCALE_Y, SCENE_JSON_ONE_F32),
            find_float_or(data_s.data, data_s.length, SCENE_JSON_KEY_SCALE_Z, SCENE_JSON_ONE_F32));
        memcpy(comp_buf, &tf, sizeof(Transform3D));
    }
    for (size_t f = SCENE_JSON_ZERO_SZ; f < desc->field_count; f += SCENE_JSON_STEP_SZ) {
        const PropertyFieldDesc *fd = &desc->fields[f];
        if (fd->field_name == NULL || fd->byte_offset + fd->byte_size > desc->component_size_bytes) { continue; }
        SceneJsonSlice val_s = {0};
        if (!scene_json_find_value(data_s, fd->field_name, &val_s)) { continue; }
        if (fd->field_kind == PROPERTY_FIELD_FLOAT32 && fd->byte_size == sizeof(float)) {
            float fv = SCENE_JSON_ZERO_F32;
            if (scene_json_parse_f32(val_s, &fv) == ENGINE_RESULT_OK) { memcpy(comp_buf + fd->byte_offset, &fv, sizeof(float)); }
        } else if (fd->field_kind == PROPERTY_FIELD_BOOL && fd->byte_size == sizeof(bool)) {
            bool bv = false;
            if (scene_json_parse_bool(val_s, &bv) == ENGINE_RESULT_OK) { memcpy(comp_buf + fd->byte_offset, &bv, sizeof(bool)); }
        } else if (fd->byte_size == sizeof(uint32_t)) {
            uint32_t uv = SCENE_JSON_U32_ZERO;
            if (scene_json_parse_u32(val_s, &uv) == ENGINE_RESULT_OK) { memcpy(comp_buf + fd->byte_offset, &uv, sizeof(uint32_t)); }
        }
    }
    engine_result_ignore(ecs_world_attach(ecs, e, comp_id, comp_buf));
}

EngineResult scene_json_loader_load_canonical(
    EcsWorld *ecs, const PropertyReflectionRegistry *reflection, SceneOpaqueComponentStore *out_opaque_store,
    SceneValidationReport *out_report, const SceneLoadOptions *options, const char *json_text, size_t text_length)
{
    if (ecs == NULL || json_text == NULL || text_length == SCENE_JSON_ZERO_SZ) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (out_report != NULL) { engine_result_ignore(scene_validation_report_init(out_report)); }
    bool partial = (options != NULL) && options->allow_partial_load;
    bool preserve_op = (options == NULL) || options->preserve_unknown_components;
    uint32_t exp_ver = (options != NULL && options->expected_schema_version != SCENE_JSON_U32_ZERO) ? options->expected_schema_version : SCENE_JSON_U32_THREE;

    SceneJsonSlice root = {json_text, text_length}, ver_slice = {0};
    uint32_t ver = SCENE_JSON_U32_ZERO;
    if (scene_json_find_value(root, SCENE_JSON_KEY_SCHEMA_VER, &ver_slice)) { engine_result_ignore(scene_json_parse_u32(ver_slice, &ver)); }
    if (ver != exp_ver) {
        if (out_report != NULL) { scene_validation_report_add_error(out_report); }
        if (!partial) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    }

    SceneJsonSlice entities = {0};
    if (!scene_json_find_array(root, SCENE_JSON_KEY_ENTITIES_UPPER, &entities) &&
        !scene_json_find_array(root, SCENE_JSON_KEY_ENTITIES_LOWER, &entities)) {
        if (out_report != NULL) { scene_validation_report_add_error(out_report); }
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }

    uint32_t local_ids[SCENE_JSON_MAX_CANONICAL_ENTITIES] = {0};
    uint32_t parent_ids[SCENE_JSON_MAX_CANONICAL_ENTITIES] = {0};
    EntityId spawned_ids[SCENE_JSON_MAX_CANONICAL_ENTITIES] = {0};
    uint32_t count = SCENE_JSON_U32_ZERO;
    size_t cursor = SCENE_JSON_ZERO_SZ;
    SceneJsonSlice entity_obj = {0};
    EngineResult res = scene_json_next_object(entities, &cursor, &entity_obj);

    while (res == ENGINE_RESULT_OK && count < SCENE_JSON_MAX_CANONICAL_ENTITIES) {
        uint32_t ent_id = count + SCENE_JSON_U32_ONE, parent_id = SCENE_JSON_U32_ZERO;
        SceneJsonSlice id_s = {0}, parent_s = {0};
        if (scene_json_find_value(entity_obj, SCENE_JSON_KEY_ENTITY_ID, &id_s)) {
            engine_result_ignore(scene_json_parse_u32(id_s, &ent_id));
        }
        if (scene_json_find_value(entity_obj, SCENE_JSON_KEY_PARENT_ID, &parent_s)) {
            engine_result_ignore(scene_json_parse_u32(parent_s, &parent_id));
        }
        EntityId e = {0};
        EngineResult spawn_res = ecs_world_spawn(ecs, &e);
        if (spawn_res != ENGINE_RESULT_OK) { return spawn_res; }
        local_ids[count] = ent_id;
        parent_ids[count] = parent_id;
        spawned_ids[count] = e;
        count += SCENE_JSON_U32_ONE;
        if (out_report != NULL) { scene_validation_report_record_entity(out_report); }

        SceneJsonSlice comps = {0};
        if (scene_json_find_array(entity_obj, SCENE_JSON_KEY_COMPONENTS, &comps)) {
            size_t c_cursor = SCENE_JSON_ZERO_SZ;
            SceneJsonSlice comp_obj = {0};
            EngineResult c_res = scene_json_next_object(comps, &c_cursor, &comp_obj);
            while (c_res == ENGINE_RESULT_OK) {
                SceneJsonSlice type_s = {0};
                if (scene_json_find_value(comp_obj, SCENE_JSON_KEY_TYPE, &type_s)) {
                    char type_name[SCENE_OPAQUE_TYPE_NAME_MAX] = {0};
                    size_t t_len = type_s.length, t_start = SCENE_JSON_ZERO_SZ;
                    if (type_s.data[SCENE_JSON_ZERO_SZ] == SCENE_JSON_CHAR_QUOTE && type_s.data[t_len - SCENE_JSON_U32_ONE] == SCENE_JSON_CHAR_QUOTE && t_len >= SCENE_JSON_U32_TWO) {
                        t_start = SCENE_JSON_ONE_SZ; t_len -= SCENE_JSON_U32_TWO;
                    }
                    if (t_len < sizeof(type_name)) {
                        memcpy(type_name, type_s.data + t_start, t_len);
                        type_name[t_len] = CHAR_NULL_TERMINATOR;
                        const ComponentReflectionDesc *desc = (reflection != NULL) ? property_reflection_find_by_name(reflection, type_name) : NULL;
                        if (desc == NULL) {
                            if (out_opaque_store != NULL && preserve_op) {
                                SceneJsonSlice op_s = comp_obj;
                                if (scene_json_find_value(comp_obj, SCENE_JSON_KEY_DATA, &op_s) && op_s.length >= SCENE_JSON_U32_TWO &&
                                    op_s.data[SCENE_JSON_ZERO_SZ] == SCENE_JSON_CHAR_BRACE_OPEN && op_s.data[op_s.length - SCENE_JSON_ONE_SZ] == SCENE_JSON_CHAR_BRACE_CLOSE) {
                                    op_s.data += SCENE_JSON_ONE_SZ; op_s.length -= SCENE_JSON_U32_TWO;
                                }
                                engine_result_ignore(scene_opaque_store_add(out_opaque_store, ent_id, type_name, op_s.data, op_s.length));
                            }
                            if (out_report != NULL) { scene_validation_report_add_unknown_component(out_report); }
                        } else {
                            attach_reflected_canonical_comp(ecs, e, reflection, desc, type_name, comp_obj);
                        }
                    }
                }
                c_res = scene_json_next_object(comps, &c_cursor, &comp_obj);
            }
        }
        res = scene_json_next_object(entities, &cursor, &entity_obj);
    }

    ComponentTypeId hier_t = find_comp_id(ecs, SCENE_COMPONENT_HIERARCHY_NAME);
    if (hier_t == ECS_INVALID_COMPONENT_TYPE_ID && count > SCENE_JSON_U32_ZERO) {
        ComponentDescriptor h_desc = {SCENE_COMPONENT_HIERARCHY_NAME, sizeof(HierarchyComponent), _Alignof(HierarchyComponent)};
        engine_result_ignore(ecs_world_register_component(ecs, &h_desc, &hier_t));
    }
    for (uint32_t p = SCENE_JSON_U32_ZERO; p < count; p += SCENE_JSON_U32_ONE) {
        if (parent_ids[p] != SCENE_JSON_U32_ZERO) {
            bool found_parent = false;
            for (uint32_t q = SCENE_JSON_U32_ZERO; q < count; q += SCENE_JSON_U32_ONE) {
                if (local_ids[q] == parent_ids[p]) {
                    found_parent = true;
                    if (hier_t != ECS_INVALID_COMPONENT_TYPE_ID) { engine_result_ignore(scene_hierarchy_attach_child(ecs, hier_t, spawned_ids[q], spawned_ids[p])); }
                    break;
                }
            }
            if (!found_parent && out_report != NULL) { scene_validation_report_add_missing_parent(out_report); }
        }
    }
    return ENGINE_RESULT_OK;
}
