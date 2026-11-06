#include "host/host_reflect.h"
#include <string.h>
#include "core/core_defs.h"
#include "host/host_internal.h"
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"
#include "renderer/passes_3d/mesh_3d_component.h"

static EntityId unpack_handle(uint64_t handle)
{
    EntityId id = {
        .index = (uint32_t)(handle & HOST_ENTITY_MASK_U32),
        .generation = (uint32_t)(handle >> HOST_ENTITY_SHIFT_GEN)
    };
    return id;
}

uint32_t host_reflect_component_count(const EngineHost *host)
{
    if (host == NULL) { return HOST_U32_ZERO; }
    SceneManager *mgr = host_internal_get_scene_manager((EngineHost *)host);
    return (mgr != NULL) ? (uint32_t)property_reflection_get_count(&mgr->reflection_registry) : HOST_U32_ZERO;
}

const char *host_reflect_component_name(const EngineHost *host, uint32_t index)
{
    if (host == NULL) { return HOST_STR_EMPTY; }
    SceneManager *mgr = host_internal_get_scene_manager((EngineHost *)host);
    if (mgr == NULL) { return HOST_STR_EMPTY; }
    const ComponentReflectionDesc *desc = property_reflection_get_desc_by_index(&mgr->reflection_registry, index);
    return (desc != NULL && desc->component_type_name != NULL) ? desc->component_type_name : HOST_STR_EMPTY;
}

uint32_t host_reflect_field_count(const EngineHost *host, uint32_t component_index)
{
    if (host == NULL) { return HOST_U32_ZERO; }
    SceneManager *mgr = host_internal_get_scene_manager((EngineHost *)host);
    if (mgr == NULL) { return HOST_U32_ZERO; }
    const ComponentReflectionDesc *desc = property_reflection_get_desc_by_index(&mgr->reflection_registry, component_index);
    return (desc != NULL) ? (uint32_t)desc->field_count : HOST_U32_ZERO;
}

const char *host_reflect_field_name(const EngineHost *host, uint32_t component_index, uint32_t field_index)
{
    if (host == NULL) { return HOST_STR_EMPTY; }
    SceneManager *mgr = host_internal_get_scene_manager((EngineHost *)host);
    if (mgr == NULL) { return HOST_STR_EMPTY; }
    const ComponentReflectionDesc *desc = property_reflection_get_desc_by_index(&mgr->reflection_registry, component_index);
    if (desc == NULL || field_index >= desc->field_count) { return HOST_STR_EMPTY; }
    return desc->fields[field_index].field_name;
}

uint32_t host_reflect_field_kind(const EngineHost *host, uint32_t component_index, uint32_t field_index)
{
    if (host == NULL) { return HOST_U32_ZERO; }
    SceneManager *mgr = host_internal_get_scene_manager((EngineHost *)host);
    if (mgr == NULL) { return HOST_U32_ZERO; }
    const ComponentReflectionDesc *desc = property_reflection_get_desc_by_index(&mgr->reflection_registry, component_index);
    if (desc == NULL || field_index >= desc->field_count) { return HOST_U32_ZERO; }
    return (uint32_t)desc->fields[field_index].field_kind;
}

bool host_reflect_has_component(const EngineHost *host, uint64_t entity_handle, const char *component_name)
{
    if (host == NULL || component_name == NULL) { return false; }
    SceneManager *mgr = host_internal_get_scene_manager((EngineHost *)host);
    EcsWorld *world = host_internal_get_ecs_world((EngineHost *)host);
    if (mgr == NULL || world == NULL) { return false; }
    ComponentTypeId tid = property_reflection_find_type_id_by_name(&mgr->reflection_registry, component_name);
    if (tid == ECS_INVALID_COMPONENT_TYPE_ID) { return false; }
    return ecs_world_has(world, unpack_handle(entity_handle), tid);
}

EngineResult host_reflect_add_component(EngineHost *host, uint64_t entity_handle, const char *component_name)
{
    if (host == NULL || component_name == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    SceneManager *mgr = host_internal_get_scene_manager(host);
    EcsWorld *world = host_internal_get_ecs_world(host);
    if (mgr == NULL || world == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }

    ComponentTypeId tid = property_reflection_find_type_id_by_name(&mgr->reflection_registry, component_name);
    if (tid == ECS_INVALID_COMPONENT_TYPE_ID) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    const ComponentReflectionDesc *desc = property_reflection_find_by_type_id(&mgr->reflection_registry, tid);
    if (desc == NULL) { return ENGINE_RESULT_ERR_NOT_FOUND; }

    size_t sz = desc->component_size_bytes;
    if (sz > HOST_SCRATCH_COMP_BUFFER_MAX) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    uint8_t scratch[HOST_SCRATCH_COMP_BUFFER_MAX];
    memset(scratch, HOST_MEMSET_ZERO, sz);
    return ecs_world_attach(world, unpack_handle(entity_handle), tid, scratch);
}

EngineResult host_reflect_remove_component(EngineHost *host, uint64_t entity_handle, const char *component_name)
{
    if (host == NULL || component_name == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    SceneManager *mgr = host_internal_get_scene_manager(host);
    EcsWorld *world = host_internal_get_ecs_world(host);
    if (mgr == NULL || world == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    ComponentTypeId tid = property_reflection_find_type_id_by_name(&mgr->reflection_registry, component_name);
    if (tid == ECS_INVALID_COMPONENT_TYPE_ID) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    return ecs_world_detach(world, unpack_handle(entity_handle), tid);
}

static uint8_t *resolve_mutable_field(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    size_t rw_bytes)
{
    if (host == NULL || component_name == NULL || field_name == NULL || rw_bytes == HOST_SZ_ZERO) { return NULL; }
    SceneManager *mgr = host_internal_get_scene_manager(host);
    EcsWorld *world = host_internal_get_ecs_world(host);
    if (mgr == NULL || world == NULL) { return NULL; }
    ComponentTypeId tid = property_reflection_find_type_id_by_name(&mgr->reflection_registry, component_name);
    const ComponentReflectionDesc *desc = property_reflection_find_by_type_id(&mgr->reflection_registry, tid);
    if (desc == NULL || desc->fields == NULL) { return NULL; }
    uint8_t *base = (uint8_t *)ecs_world_get_mut(world, unpack_handle(entity_handle), tid);
    if (base == NULL) { return NULL; }
    for (size_t i = HOST_SZ_ZERO; i < desc->field_count; i += HOST_SZ_ONE) {
        const PropertyFieldDesc *f = &desc->fields[i];
        if (f->field_name != NULL && strcmp(f->field_name, field_name) == HOST_MEMSET_ZERO) {
            if (f->byte_offset + rw_bytes <= desc->component_size_bytes && rw_bytes <= f->byte_size) {
                return base + f->byte_offset;
            }
            return NULL;
        }
    }
    return NULL;
}

EngineResult host_reflect_set_field_floats(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    const float *values,
    uint32_t float_count)
{
    if (values == NULL || float_count == HOST_U32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    size_t bytes = (size_t)float_count * sizeof(float);
    uint8_t *dst = resolve_mutable_field(host, entity_handle, component_name, field_name, bytes);
    if (dst == NULL) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    memcpy(dst, values, bytes);
    return ENGINE_RESULT_OK;
}

EngineResult host_reflect_set_field_int(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    int32_t value)
{
    uint8_t *dst_i32 = resolve_mutable_field(host, entity_handle, component_name, field_name, sizeof(int32_t));
    if (dst_i32 != NULL) {
        memcpy(dst_i32, &value, sizeof(int32_t));
        return ENGINE_RESULT_OK;
    }
    uint8_t *dst_bool = resolve_mutable_field(host, entity_handle, component_name, field_name, sizeof(bool));
    if (dst_bool != NULL) {
        bool bval = (value != HOST_MEMSET_ZERO);
        memcpy(dst_bool, &bval, sizeof(bool));
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult host_reflect_get_field_floats(
    const EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    float *out_values,
    uint32_t float_count)
{
    if (out_values == NULL || float_count == HOST_U32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    size_t bytes = (size_t)float_count * sizeof(float);
    const uint8_t *src = resolve_mutable_field((EngineHost *)host, entity_handle, component_name, field_name, bytes);
    if (src == NULL) { return ENGINE_RESULT_ERR_NOT_FOUND; }
    memcpy(out_values, src, bytes);
    return ENGINE_RESULT_OK;
}

EngineResult host_reflect_get_field_int(
    const EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    int32_t *out_value)
{
    if (out_value == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    const uint8_t *src_i32 = resolve_mutable_field((EngineHost *)host, entity_handle, component_name, field_name, sizeof(int32_t));
    if (src_i32 != NULL) {
        memcpy(out_value, src_i32, sizeof(int32_t));
        return ENGINE_RESULT_OK;
    }
    const uint8_t *src_bool = resolve_mutable_field((EngineHost *)host, entity_handle, component_name, field_name, sizeof(bool));
    if (src_bool != NULL) {
        bool bval = false;
        memcpy(&bval, src_bool, sizeof(bool));
        *out_value = bval ? (int32_t)HOST_U32_ONE : (int32_t)HOST_U32_ZERO;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

void host_reflect_register_builtin(EngineHost *host)
{
    if (host == NULL) { return; }
    SceneManager *mgr = host_internal_get_scene_manager(host);
    EngineSubsystems *sub = host_internal_get_subsystems(host);
    if (mgr == NULL || sub == NULL) { return; }

    static const PropertyFieldDesc tf_fields[] = {
        { HOST_REFL_FIELD_POSITION, PROPERTY_FIELD_VEC3, offsetof(Transform3D, position), sizeof(Vec3) },
        { HOST_REFL_FIELD_ROTATION, PROPERTY_FIELD_QUAT, offsetof(Transform3D, rotation), sizeof(Quat) },
        { HOST_REFL_FIELD_SCALE, PROPERTY_FIELD_VEC3, offsetof(Transform3D, scale), sizeof(Vec3) }
    };
    const ComponentReflectionDesc tf_desc = { HOST_REFL_NAME_TRANSFORM, HOST_REFL_SCHEMA_VER, sizeof(Transform3D), _Alignof(Transform3D), tf_fields, sizeof(tf_fields) / sizeof(tf_fields[HOST_SZ_ZERO]) };
    static const PropertyFieldDesc sp_fields[] = {
        { HOST_REFL_FIELD_SIZE, PROPERTY_FIELD_VEC2, offsetof(Sprite2DComponent, size), sizeof(Vec2) },
        { HOST_REFL_FIELD_COLOR_TINT, PROPERTY_FIELD_VEC4, offsetof(Sprite2DComponent, color_tint), sizeof(Vec4) },
        { HOST_REFL_FIELD_VISIBLE, PROPERTY_FIELD_BOOL, offsetof(Sprite2DComponent, visible), sizeof(bool) }
    };
    const ComponentReflectionDesc sp_desc = { HOST_REFL_NAME_SPRITE, HOST_REFL_SCHEMA_VER, sizeof(Sprite2DComponent), _Alignof(Sprite2DComponent), sp_fields, sizeof(sp_fields) / sizeof(sp_fields[HOST_SZ_ZERO]) };
    static const PropertyFieldDesc cam_fields[] = {
        { HOST_REFL_FIELD_FOV, PROPERTY_FIELD_FLOAT32, offsetof(CameraComponent, fov_y_degrees), sizeof(float) },
        { HOST_REFL_FIELD_ORTHO, PROPERTY_FIELD_FLOAT32, offsetof(CameraComponent, ortho_size), sizeof(float) }
    };
    const ComponentReflectionDesc cam_desc = { HOST_REFL_NAME_CAMERA, HOST_REFL_SCHEMA_VER, sizeof(CameraComponent), _Alignof(CameraComponent), cam_fields, sizeof(cam_fields) / sizeof(cam_fields[HOST_SZ_ZERO]) };
    static const PropertyFieldDesc rb2d_fields[] = {
        { HOST_REFL_FIELD_BODY_TYPE, PROPERTY_FIELD_INT32, offsetof(RigidBody2DComponent, type), sizeof(int32_t) },
        { HOST_REFL_FIELD_MASS, PROPERTY_FIELD_FLOAT32, offsetof(RigidBody2DComponent, mass), sizeof(float) },
        { HOST_REFL_FIELD_GRAVITY_SCALE, PROPERTY_FIELD_FLOAT32, offsetof(RigidBody2DComponent, gravity_scale), sizeof(float) },
        { HOST_REFL_FIELD_LINEAR_VEL, PROPERTY_FIELD_VEC2, offsetof(RigidBody2DComponent, linear_velocity), sizeof(Vec2) },
        { HOST_REFL_FIELD_IS_PLAYER, PROPERTY_FIELD_BOOL, offsetof(RigidBody2DComponent, is_player), sizeof(bool) },
        { HOST_REFL_FIELD_IS_ENEMY, PROPERTY_FIELD_BOOL, offsetof(RigidBody2DComponent, is_enemy), sizeof(bool) }
    };
    const ComponentReflectionDesc rb2d_desc = { HOST_REFL_NAME_RB2D, HOST_REFL_SCHEMA_VER, sizeof(RigidBody2DComponent), _Alignof(RigidBody2DComponent), rb2d_fields, sizeof(rb2d_fields) / sizeof(rb2d_fields[HOST_SZ_ZERO]) };
    static const PropertyFieldDesc col2d_fields[] = {
        { HOST_REFL_FIELD_HALF_EXTENTS, PROPERTY_FIELD_VEC2, offsetof(Collider2DComponent, half_extents), sizeof(Vec2) },
        { HOST_REFL_FIELD_RADIUS, PROPERTY_FIELD_FLOAT32, offsetof(Collider2DComponent, radius), sizeof(float) },
        { HOST_REFL_FIELD_IS_TRIGGER, PROPERTY_FIELD_BOOL, offsetof(Collider2DComponent, is_trigger), sizeof(bool) }
    };
    const ComponentReflectionDesc col2d_desc = { HOST_REFL_NAME_COL2D, HOST_REFL_SCHEMA_VER, sizeof(Collider2DComponent), _Alignof(Collider2DComponent), col2d_fields, sizeof(col2d_fields) / sizeof(col2d_fields[HOST_SZ_ZERO]) };
    engine_result_ignore(scene_manager_register_component(mgr, sub->transform_type, &tf_desc));
    engine_result_ignore(scene_manager_register_component(mgr, sub->sprite_type, &sp_desc));
    engine_result_ignore(scene_manager_register_component(mgr, sub->camera_type, &cam_desc));
    engine_result_ignore(scene_manager_register_component(mgr, sub->rb2d_type, &rb2d_desc));
    engine_result_ignore(scene_manager_register_component(mgr, sub->col2d_type, &col2d_desc));
    const ComponentReflectionDesc *mesh_desc = mesh_3d_component_get_reflection_desc();
    if (mesh_desc != NULL) {
        engine_result_ignore(scene_manager_register_component(mgr, sub->mesh_type, mesh_desc));
    }
}
