#include "game/fps_scene_bindings.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_hospital_props.h"
#include "math/quat.h"
#include "math/scalar_ops.h"
#include "math/transform3d.h"

static const PropertyFieldDesc INTERACTABLE_FIELDS[] = {
    { FPS_FIELD_PERSISTENT_ID, PROPERTY_FIELD_UINT32, offsetof(FpsInteractableComponent, persistent_id), sizeof(uint32_t) },
    { FPS_FIELD_ROLE, PROPERTY_FIELD_UINT32, offsetof(FpsInteractableComponent, role), sizeof(uint32_t) },
    { FPS_FIELD_PROFILE_ID, PROPERTY_FIELD_UINT32, offsetof(FpsInteractableComponent, profile_id), sizeof(uint32_t) },
    { FPS_FIELD_ASSET_ID, PROPERTY_FIELD_UINT32, offsetof(FpsInteractableComponent, asset_id), sizeof(uint32_t) },
    { FPS_FIELD_PRIMARY_SOCKET, PROPERTY_FIELD_UINT32, offsetof(FpsInteractableComponent, primary_socket_id), sizeof(uint32_t) },
    { FPS_FIELD_SECONDARY_SOCKET, PROPERTY_FIELD_UINT32, offsetof(FpsInteractableComponent, secondary_socket_id), sizeof(uint32_t) },
    { FPS_FIELD_ROOM_INDEX, PROPERTY_FIELD_UINT32, offsetof(FpsInteractableComponent, room_index), sizeof(uint32_t) },
    { FPS_FIELD_REACH_DISTANCE, PROPERTY_FIELD_FLOAT32, offsetof(FpsInteractableComponent, reach_distance), sizeof(float) },
    { FPS_FIELD_LOCAL_BOUNDS, PROPERTY_FIELD_VEC3, offsetof(FpsInteractableComponent, local_bounds_size), sizeof(Vec3) },
    { FPS_FIELD_IS_ENABLED, PROPERTY_FIELD_BOOL, offsetof(FpsInteractableComponent, is_enabled), sizeof(bool) }
};

static const ComponentReflectionDesc INTERACTABLE_DESC = {
    FPS_COMP_NAME_INTERACTABLE, FPS_SCENE_SCHEMA_VERSION, sizeof(FpsInteractableComponent),
    _Alignof(FpsInteractableComponent), INTERACTABLE_FIELDS,
    sizeof(INTERACTABLE_FIELDS) / sizeof(INTERACTABLE_FIELDS[INDEX_FIRST])
};

static const PropertyFieldDesc HINGE_FIELDS[] = {
    { FPS_FIELD_DOOR_INDEX, PROPERTY_FIELD_UINT32, offsetof(FpsHingeComponent, door_index), sizeof(uint32_t) },
    { FPS_FIELD_HINGE_OFFSET, PROPERTY_FIELD_VEC3, offsetof(FpsHingeComponent, hinge_offset), sizeof(Vec3) },
    { FPS_FIELD_HANDLE_OFFSET, PROPERTY_FIELD_VEC3, offsetof(FpsHingeComponent, handle_offset), sizeof(Vec3) },
    { FPS_FIELD_LEAF_DIMS, PROPERTY_FIELD_VEC3, offsetof(FpsHingeComponent, leaf_dimensions), sizeof(Vec3) },
    { FPS_FIELD_CLOSED_ANGLE, PROPERTY_FIELD_FLOAT32, offsetof(FpsHingeComponent, closed_angle_deg), sizeof(float) },
    { FPS_FIELD_OPEN_ANGLE, PROPERTY_FIELD_FLOAT32, offsetof(FpsHingeComponent, open_angle_deg), sizeof(float) },
    { FPS_FIELD_CURRENT_ANGLE, PROPERTY_FIELD_FLOAT32, offsetof(FpsHingeComponent, current_angle_deg), sizeof(float) },
    { FPS_FIELD_OPEN_DIRECTION, PROPERTY_FIELD_INT32, offsetof(FpsHingeComponent, open_direction), sizeof(int32_t) },
    { FPS_FIELD_IS_LOCKED, PROPERTY_FIELD_BOOL, offsetof(FpsHingeComponent, is_locked), sizeof(bool) },
    { FPS_FIELD_IS_OPEN, PROPERTY_FIELD_BOOL, offsetof(FpsHingeComponent, is_open), sizeof(bool) }
};

static const ComponentReflectionDesc HINGE_DESC = {
    FPS_COMP_NAME_HINGE, FPS_SCENE_SCHEMA_VERSION, sizeof(FpsHingeComponent),
    _Alignof(FpsHingeComponent), HINGE_FIELDS,
    sizeof(HINGE_FIELDS) / sizeof(HINGE_FIELDS[INDEX_FIRST])
};

static const PropertyFieldDesc GURNEY_FIELDS[] = {
    { FPS_FIELD_ENTRY_OFFSET, PROPERTY_FIELD_VEC3, offsetof(FpsGurneyComponent, entry_offset), sizeof(Vec3) },
    { FPS_FIELD_LYING_OFFSET, PROPERTY_FIELD_VEC3, offsetof(FpsGurneyComponent, lying_offset), sizeof(Vec3) },
    { FPS_FIELD_EXIT_PRIMARY, PROPERTY_FIELD_VEC3, offsetof(FpsGurneyComponent, exit_offset_primary), sizeof(Vec3) },
    { FPS_FIELD_EXIT_SECONDARY, PROPERTY_FIELD_VEC3, offsetof(FpsGurneyComponent, exit_offset_secondary), sizeof(Vec3) },
    { FPS_FIELD_LOOK_YAW, PROPERTY_FIELD_FLOAT32, offsetof(FpsGurneyComponent, look_yaw_deg), sizeof(float) },
    { FPS_FIELD_MAX_YAW_DELTA, PROPERTY_FIELD_FLOAT32, offsetof(FpsGurneyComponent, max_yaw_delta_deg), sizeof(float) },
    { FPS_FIELD_MAX_PITCH_DELTA, PROPERTY_FIELD_FLOAT32, offsetof(FpsGurneyComponent, max_pitch_delta_deg), sizeof(float) },
    { FPS_FIELD_OCCUPANT_GEN, PROPERTY_FIELD_UINT32, offsetof(FpsGurneyComponent, occupant_generation), sizeof(uint32_t) },
    { FPS_FIELD_IS_OCCUPIED, PROPERTY_FIELD_BOOL, offsetof(FpsGurneyComponent, is_occupied), sizeof(bool) }
};

static const ComponentReflectionDesc GURNEY_DESC = {
    FPS_COMP_NAME_GURNEY, FPS_SCENE_SCHEMA_VERSION, sizeof(FpsGurneyComponent),
    _Alignof(FpsGurneyComponent), GURNEY_FIELDS,
    sizeof(GURNEY_FIELDS) / sizeof(GURNEY_FIELDS[INDEX_FIRST])
};

const ComponentReflectionDesc *fps_interactable_component_get_reflection_desc(void) { return &INTERACTABLE_DESC; }
const ComponentReflectionDesc *fps_hinge_component_get_reflection_desc(void) { return &HINGE_DESC; }
const ComponentReflectionDesc *fps_gurney_component_get_reflection_desc(void) { return &GURNEY_DESC; }

static EngineResult ensure_comp(EcsWorld *ecs, PropertyReflectionRegistry *refl, const ComponentReflectionDesc *desc, size_t sz, size_t al, const char *name, ComponentTypeId *out_id)
{
    for (size_t i = INDEX_FIRST; i < ecs->component_count; i += INDEX_STEP) {
        if (ecs->component_registered[i] && ecs->descriptors[i].name != NULL && strcmp(ecs->descriptors[i].name, name) == I32_ZERO) {
            *out_id = (ComponentTypeId)i;
            if (refl != NULL && property_reflection_find_by_type_id(refl, *out_id) == NULL && desc != NULL) {
                return property_reflection_register(refl, *out_id, desc);
            }
            return ENGINE_RESULT_OK;
        }
    }
    ComponentDescriptor cd = { .name = name, .size = sz, .alignment = al };
    EngineResult res = ecs_world_register_component(ecs, &cd, out_id);
    if (res == ENGINE_RESULT_OK && refl != NULL && desc != NULL) {
        res = property_reflection_register(refl, *out_id, desc);
    }
    return res;
}

EngineResult fps_scene_bindings_register(EcsWorld *ecs, PropertyReflectionRegistry *optional_reflection, FpsSceneComponentTypes *out_types)
{
    if (ecs == NULL || out_types == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsSceneComponentTypes types = {0};
    EngineResult res = ensure_comp(ecs, NULL, NULL, sizeof(Transform3D), _Alignof(Transform3D), FPS_COMP_NAME_TRANSFORM, &types.transform_type);
    if (res == ENGINE_RESULT_OK) { res = ensure_comp(ecs, optional_reflection, &INTERACTABLE_DESC, sizeof(FpsInteractableComponent), _Alignof(FpsInteractableComponent), FPS_COMP_NAME_INTERACTABLE, &types.interactable_type); }
    if (res == ENGINE_RESULT_OK) { res = ensure_comp(ecs, optional_reflection, &HINGE_DESC, sizeof(FpsHingeComponent), _Alignof(FpsHingeComponent), FPS_COMP_NAME_HINGE, &types.hinge_type); }
    if (res == ENGINE_RESULT_OK) { res = ensure_comp(ecs, optional_reflection, &GURNEY_DESC, sizeof(FpsGurneyComponent), _Alignof(FpsGurneyComponent), FPS_COMP_NAME_GURNEY, &types.gurney_type); }
    if (res == ENGINE_RESULT_OK) {
        types.is_registered = true;
        *out_types = types;
    }
    return res;
}

EngineResult fps_scene_bindings_validate_interactable(const FpsInteractableComponent *comp)
{
    if (comp == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (comp->role == FPS_INTERACTABLE_ROLE_NONE || comp->role >= FPS_INTERACTABLE_ROLE_COUNT ||
        comp->profile_id == FPS_INTERACT_PROFILE_NONE || comp->profile_id >= FPS_INTERACT_PROFILE_COUNT ||
        comp->room_index >= FPS_HOSPITAL_ROOM_COUNT || !isfinite(comp->reach_distance) || comp->reach_distance <= FPS_F32_ZERO ||
        !isfinite(comp->local_bounds_size.x) || !isfinite(comp->local_bounds_size.y) || !isfinite(comp->local_bounds_size.z) ||
        comp->local_bounds_size.x <= FPS_F32_ZERO || comp->local_bounds_size.y <= FPS_F32_ZERO || comp->local_bounds_size.z <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    if (comp->asset_id == FPS_INTERACT_ASSET_NONE || comp->asset_id >= FPS_INTERACT_ASSET_COUNT) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult spawn_door_entity(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *hospital, uint32_t door_idx)
{
    EntityId id = {0};
    EngineResult res = ecs_world_spawn(ecs, &id);
    if (res != ENGINE_RESULT_OK) { return res; }
    const FpsHospitalDoor *door = &hospital->doors[door_idx];
    bool is_final = (door_idx == (FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE));
    Transform3D tf = transform3d_identity();
    tf.position = door->position;
    tf.rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(door->yaw_degrees), FPS_F32_ZERO);
    uint32_t room_idx = FPS_U32_ZERO;
    engine_result_ignore(fps_hospital_get_room_by_position(hospital, door->position, &room_idx));
    float door_h = hospital->rooms[room_idx].extents.y > FPS_F32_ZERO ? hospital->rooms[room_idx].extents.y : FPS_DOOR_DEFAULT_HEIGHT;
    FpsInteractableComponent ic = {
        FPS_PERSISTENT_ID_DOOR_BASE + door_idx, FPS_INTERACTABLE_ROLE_DOOR,
        is_final ? FPS_INTERACT_PROFILE_QUARANTINE_DOOR : FPS_INTERACT_PROFILE_HOSPITAL_DOOR,
        FPS_INTERACT_ASSET_DOOR, FPS_INTERACT_SOCKET_DOOR_HANDLE, FPS_INTERACT_SOCKET_NONE,
        room_idx, FPS_INTERACT_DEFAULT_REACH,
        vec3_create(FPS_DOOR_DEFAULT_WIDTH, door_h, FPS_DOOR_DEFAULT_THICK), true
    };
    FpsHingeComponent hc = {
        door_idx, vec3_create(FPS_HINGE_DEFAULT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO),
        vec3_create(FPS_HINGE_HANDLE_OFFSET_X, FPS_HINGE_HANDLE_OFFSET_Y, FPS_F32_ZERO),
        ic.local_bounds_size, FPS_F32_ZERO, FPS_HINGE_DEFAULT_OPEN_DEG,
        door->is_open ? FPS_HINGE_DEFAULT_OPEN_DEG : FPS_F32_ZERO, (int32_t)FPS_U32_ONE,
        is_final ? true : door->is_locked, door->is_open
    };
    res = ecs_world_attach(ecs, id, types->transform_type, &tf);
    if (res == ENGINE_RESULT_OK) { res = ecs_world_attach(ecs, id, types->interactable_type, &ic); }
    if (res == ENGINE_RESULT_OK) { res = ecs_world_attach(ecs, id, types->hinge_type, &hc); }
    return res;
}

static EngineResult spawn_default_prop_entity(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *hospital, uint32_t room_idx, uint32_t kind)
{
    EntityId id = {0};
    EngineResult res = ecs_world_spawn(ecs, &id);
    if (res != ENGINE_RESULT_OK) { return res; }
    const FpsHospitalPropProfile *prof = &hospital->props[kind];
    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(hospital->rooms[room_idx].center.x + prof->placement.x, FPS_F32_ZERO, hospital->rooms[room_idx].center.z + prof->placement.y);
    tf.rotation = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(prof->placement.z), FPS_F32_ZERO);
    float s = prof->placement.w > FPS_F32_ZERO ? prof->placement.w : FPS_F32_ONE;
    tf.scale = vec3_create(s, s, s);
    bool is_gurney = (kind == FPS_HOSPITAL_PROP_GURNEY);
    Vec3 dims = (prof->dimensions.x > FPS_F32_ZERO) ? prof->dimensions :
        (is_gurney ? vec3_create(FPS_GURNEY_DEFAULT_DIM_X, FPS_GURNEY_DEFAULT_DIM_Y, FPS_GURNEY_DEFAULT_DIM_Z) :
                     vec3_create(FPS_VENDING_DEFAULT_DIM_X, FPS_VENDING_DEFAULT_DIM_Y, FPS_VENDING_DEFAULT_DIM_Z));
    FpsInteractableComponent ic = {
        FPS_PERSISTENT_ID_PROP_BASE + room_idx * FPS_HOSPITAL_PROP_KIND_COUNT + kind,
        is_gurney ? FPS_INTERACTABLE_ROLE_GURNEY : FPS_INTERACTABLE_ROLE_VENDING,
        is_gurney ? FPS_INTERACT_PROFILE_HOSPITAL_GURNEY : FPS_INTERACT_PROFILE_VENDING_MACHINE,
        is_gurney ? FPS_INTERACT_ASSET_GURNEY : FPS_INTERACT_ASSET_VENDING,
        is_gurney ? FPS_INTERACT_SOCKET_GURNEY_LYING : FPS_INTERACT_SOCKET_NONE,
        is_gurney ? FPS_INTERACT_SOCKET_GURNEY_EXIT_LEFT : FPS_INTERACT_SOCKET_NONE,
        room_idx, FPS_INTERACT_DEFAULT_REACH, dims, true
    };
    res = ecs_world_attach(ecs, id, types->transform_type, &tf);
    if (res == ENGINE_RESULT_OK) { res = ecs_world_attach(ecs, id, types->interactable_type, &ic); }
    if (res == ENGINE_RESULT_OK && is_gurney) {
        FpsGurneyComponent gc = {
            vec3_create(-FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO),
            vec3_create(FPS_F32_ZERO, FPS_GURNEY_LYING_HEIGHT, FPS_F32_ZERO),
            vec3_create(-FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO),
            vec3_create(FPS_GURNEY_EXIT_OFFSET_X, FPS_F32_ZERO, FPS_F32_ZERO),
            prof->placement.z, FPS_GURNEY_MAX_YAW_DEG, FPS_GURNEY_MAX_PITCH_DEG, FPS_U32_ZERO, false
        };
        res = ecs_world_attach(ecs, id, types->gurney_type, &gc);
    }
    return res;
}

EngineResult fps_scene_bindings_populate_defaults(EcsWorld *ecs, const FpsSceneComponentTypes *types, const FpsHospital *hospital)
{
    if (ecs == NULL || types == NULL || !types->is_registered || hospital == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t d = FPS_U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += FPS_U32_ONE) {
        EngineResult res = spawn_door_entity(ecs, types, hospital, d);
        if (res != ENGINE_RESULT_OK) { return res; }
    }
    if (hospital->has_props) {
        for (uint32_t r = FPS_U32_ZERO; r < FPS_HOSPITAL_ROOM_COUNT; r += FPS_U32_ONE) {
            for (uint32_t k = FPS_U32_ZERO; k < FPS_HOSPITAL_PROP_KIND_COUNT; k += FPS_U32_ONE) {
                EngineResult res = spawn_default_prop_entity(ecs, types, hospital, r, k);
                if (res != ENGINE_RESULT_OK) { return res; }
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_scene_bindings_apply_to_hospital(const EcsWorld *ecs, const FpsSceneComponentTypes *types, FpsHospital *hospital)
{
    if (ecs == NULL || types == NULL || !types->is_registered || hospital == NULL || types->interactable_type >= ecs->component_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const EcsSparseSet *set = &ecs->sparse_sets[types->interactable_type];
    if (set->dense_count == SIZE_ZERO) { return ENGINE_RESULT_OK; }
    hospital->prop_instance_count = FPS_U32_ZERO;
    for (size_t i = INDEX_FIRST; i < set->dense_count; i += INDEX_STEP) {
        EntityId id = set->dense_entities[i];
        const FpsInteractableComponent *ic = (const FpsInteractableComponent *)ecs_world_get(ecs, id, types->interactable_type);
        const Transform3D *tf = (const Transform3D *)ecs_world_get(ecs, id, types->transform_type);
        if (ic == NULL || tf == NULL) { continue; }
        EngineResult val = fps_scene_bindings_validate_interactable(ic);
        if (val != ENGINE_RESULT_OK) { return val; }
        Vec3 fwd = quat_rotate_vec3(tf->rotation, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
        float yaw_deg = math_rad_to_deg_f32(atan2f(fwd.x, fwd.z));
        uint32_t room_idx = ic->room_index;
        engine_result_ignore(fps_hospital_get_room_by_position(hospital, tf->position, &room_idx));
        if (ic->role == FPS_INTERACTABLE_ROLE_DOOR) {
            const FpsHingeComponent *hc = (const FpsHingeComponent *)ecs_world_get(ecs, id, types->hinge_type);
            uint32_t d_idx = (hc != NULL) ? hc->door_index : (ic->persistent_id >= FPS_PERSISTENT_ID_DOOR_BASE ? ic->persistent_id - FPS_PERSISTENT_ID_DOOR_BASE : FPS_U32_ZERO);
            if (d_idx >= FPS_HOSPITAL_DOOR_COUNT) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
            FpsHospitalDoor *door = &hospital->doors[d_idx];
            door->entity_id = id.index;
            door->generation = id.generation > FPS_U32_ZERO ? id.generation : FPS_U32_ONE;
            door->is_despawned = !ic->is_enabled;
            door->profile_id = ic->profile_id;
            door->asset_id = ic->asset_id;
            door->socket_id = ic->primary_socket_id;
            door->position = tf->position;
            door->yaw_degrees = yaw_deg;
            door->is_open = (hc != NULL) ? hc->is_open : door->is_open;
            door->is_locked = (d_idx == (FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE)) ? true : ((hc != NULL) ? hc->is_locked : door->is_locked);
            if (hc != NULL) {
                door->hinge_offset = hc->hinge_offset;
                door->handle_offset = hc->handle_offset;
                door->leaf_dimensions = hc->leaf_dimensions;
                door->closed_angle_deg = hc->closed_angle_deg;
                door->open_angle_deg = hc->open_angle_deg;
                door->current_angle_deg = hc->current_angle_deg;
                door->open_direction = hc->open_direction;
                door->target_angle_deg = hc->is_open ? ((float)hc->open_direction * hc->open_angle_deg) : hc->closed_angle_deg;
                door->has_hinge_state = true;
            }
        } else if (ic->role == FPS_INTERACTABLE_ROLE_GURNEY || ic->role == FPS_INTERACTABLE_ROLE_FRIDGE || ic->role == FPS_INTERACTABLE_ROLE_VENDING || ic->role == FPS_INTERACTABLE_ROLE_TRAINING_TARGET) {
            if (hospital->prop_instance_count >= FPS_HOSPITAL_PROP_INSTANCE_CAPACITY) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
            uint32_t mkind = (ic->role == FPS_INTERACTABLE_ROLE_GURNEY) ? FPS_HOSPITAL_PROP_GURNEY :
                ((ic->role == FPS_INTERACTABLE_ROLE_FRIDGE) ? FPS_HOSPITAL_PROP_FRIDGE :
                ((ic->role == FPS_INTERACTABLE_ROLE_VENDING) ? FPS_HOSPITAL_PROP_VENDING : FPS_HOSPITAL_PROP_KIND_COUNT));
            FpsHospitalPropInstance *inst = &hospital->prop_instances[hospital->prop_instance_count++];
            if (ic->role == FPS_INTERACTABLE_ROLE_FRIDGE) { engine_result_ignore(fps_hospital_prop_init_fridge(inst, room_idx, tf->position, yaw_deg)); }
            inst->entity_id = id.index;
            inst->persistent_id = ic->persistent_id;
            inst->generation = id.generation > FPS_U32_ZERO ? id.generation : FPS_U32_ONE;
            inst->is_despawned = !ic->is_enabled;
            inst->is_open = false; inst->is_occupied = false; inst->occupant_generation = FPS_U32_ZERO;
            inst->room_index = room_idx; inst->model_kind = mkind; inst->role_id = ic->role;
            inst->profile_id = ic->profile_id; inst->asset_id = ic->asset_id; inst->socket_id = ic->primary_socket_id;
            inst->position = tf->position; inst->yaw_degrees = yaw_deg; inst->rotation = tf->rotation; inst->scale = tf->scale; inst->dimensions = ic->local_bounds_size;
            const FpsGurneyComponent *gc = (const FpsGurneyComponent *)ecs_world_get(ecs, id, types->gurney_type);
            if (gc != NULL) {
                inst->is_occupied = gc->is_occupied; inst->occupant_generation = gc->occupant_generation;
                inst->entry_offset = gc->entry_offset; inst->lying_offset = gc->lying_offset;
                inst->exit_offset_primary = gc->exit_offset_primary; inst->exit_offset_secondary = gc->exit_offset_secondary;
                inst->look_yaw_deg = gc->look_yaw_deg; inst->max_yaw_delta_deg = gc->max_yaw_delta_deg;
                inst->max_pitch_delta_deg = gc->max_pitch_delta_deg; inst->has_gurney_profile = true;
            }
            const FpsHingeComponent *hc = (const FpsHingeComponent *)ecs_world_get(ecs, id, types->hinge_type);
            if (hc != NULL) {
                if (vec3_length_sq(hc->hinge_offset) > MATH_EPSILON_F32) { inst->hinge_offset = hc->hinge_offset; }
                if (vec3_length_sq(hc->handle_offset) > MATH_EPSILON_F32) { inst->handle_offset = hc->handle_offset; }
                if (hc->leaf_dimensions.x > FPS_F32_ZERO) { inst->leaf_dimensions = hc->leaf_dimensions; }
                inst->closed_angle_deg = hc->closed_angle_deg;
                if (hc->open_angle_deg > FPS_F32_ZERO) { inst->open_angle_deg = hc->open_angle_deg; }
                if (hc->open_direction != I32_ZERO) { inst->open_direction = hc->open_direction; }
                inst->is_open = hc->is_open;
                inst->current_angle_deg = (fabsf(hc->current_angle_deg) > MATH_EPSILON_F32 || !hc->is_open) ?
                    hc->current_angle_deg : ((float)inst->open_direction * inst->open_angle_deg);
                inst->target_angle_deg = inst->current_angle_deg;
                inst->has_hinge_state = true; inst->has_explicit_angle = true;
            }
        }
    }
    hospital->has_props = (hospital->prop_instance_count > FPS_U32_ZERO) || hospital->has_props;
    return ENGINE_RESULT_OK;
}
