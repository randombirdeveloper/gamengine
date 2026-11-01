#include "renderer/core/render_interpolation.h"
#include <string.h>
#include "math/quat.h"
#include "math/vec3.h"
#include "memory/memory_defs.h"

static EngineResult ensure_capacity(RenderInterpolation *interp, size_t min_capacity)
{
    if (interp->capacity >= min_capacity) {
        return ENGINE_RESULT_OK;
    }
    size_t new_cap = interp->capacity;
    if (new_cap == RENDER_INTERPOLATION_SZ_ZERO) {
        new_cap = RENDER_INTERPOLATION_DEFAULT_CAPACITY;
    }
    while (new_cap < min_capacity) {
        if (new_cap > (SIZE_MAX / RENDER_INTERPOLATION_GROWTH_FACTOR)) {
            return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
        }
        new_cap *= RENDER_INTERPOLATION_GROWTH_FACTOR;
    }
    if (new_cap > (SIZE_MAX / sizeof(RenderInterpolationSlot))) {
        return ENGINE_RESULT_ERR_OUT_OF_MEMORY;
    }
    size_t new_bytes = new_cap * sizeof(RenderInterpolationSlot);
    RenderInterpolationSlot *new_slots = NULL;
    EngineResult res = allocator_alloc_zeroed(
        interp->allocator,
        new_bytes,
        MEMORY_DEFAULT_ALIGNMENT_BYTES,
        (void **)&new_slots);
    if (engine_result_is_error(res)) {
        return res;
    }
    if (interp->slots != NULL && interp->capacity > RENDER_INTERPOLATION_SZ_ZERO) {
        size_t old_bytes = interp->capacity * sizeof(RenderInterpolationSlot);
        memcpy(new_slots, interp->slots, old_bytes);
        engine_result_ignore(allocator_free(interp->allocator, interp->slots, old_bytes));
    }
    interp->slots = new_slots;
    interp->capacity = new_cap;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult render_interpolation_init(
    RenderInterpolation *interp,
    Allocator *allocator,
    size_t initial_capacity)
{
    if (interp == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(interp, RENDER_INTERPOLATION_MEMSET_ZERO, sizeof(RenderInterpolation));
    interp->allocator = allocator;
    size_t cap = (initial_capacity > RENDER_INTERPOLATION_SZ_ZERO)
        ? initial_capacity : RENDER_INTERPOLATION_DEFAULT_CAPACITY;
    return ensure_capacity(interp, cap);
}

void render_interpolation_cleanup(RenderInterpolation *interp)
{
    if (interp == NULL || interp->allocator == NULL) {
        return;
    }
    if (interp->slots != NULL && interp->capacity > RENDER_INTERPOLATION_SZ_ZERO) {
        engine_result_ignore(allocator_free(
            interp->allocator,
            interp->slots,
            interp->capacity * sizeof(RenderInterpolationSlot)));
    }
    memset(interp, RENDER_INTERPOLATION_MEMSET_ZERO, sizeof(RenderInterpolation));
}

ENGINE_NODISCARD EngineResult render_interpolation_reset(RenderInterpolation *interp)
{
    if (interp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (interp->slots != NULL && interp->capacity > RENDER_INTERPOLATION_SZ_ZERO) {
        memset(
            interp->slots,
            RENDER_INTERPOLATION_MEMSET_ZERO,
            interp->capacity * sizeof(RenderInterpolationSlot));
    }
    interp->active_count = RENDER_INTERPOLATION_SZ_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult render_interpolation_pre_step(
    RenderInterpolation *interp,
    const EcsWorld *world,
    ComponentTypeId transform_type)
{
    if (interp == NULL || world == NULL || transform_type == ECS_INVALID_COMPONENT_TYPE_ID) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (transform_type >= world->component_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const EcsSparseSet *set = &world->sparse_sets[transform_type];
    for (size_t i = RENDER_INTERPOLATION_SZ_ZERO; i < set->dense_count; i += RENDER_INTERPOLATION_SZ_ONE) {
        EntityId ent = set->dense_entities[i];
        if (!entity_id_is_valid(ent)) {
            continue;
        }
        EngineResult res = ensure_capacity(interp, (size_t)ent.index + RENDER_INTERPOLATION_SZ_ONE);
        if (engine_result_is_error(res)) {
            return res;
        }
        RenderInterpolationSlot *slot = &interp->slots[ent.index];
        if (slot->is_active && slot->entity.generation == ent.generation) {
            slot->prev_pose = slot->curr_pose;
        } else {
            const Transform3D *cur = (const Transform3D *)ecs_world_get(world, ent, transform_type);
            if (cur != NULL) {
                slot->entity = ent;
                slot->prev_pose = *cur;
                slot->curr_pose = *cur;
                if (!slot->is_active) {
                    slot->is_active = true;
                    interp->active_count += RENDER_INTERPOLATION_SZ_ONE;
                }
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult render_interpolation_post_step(
    RenderInterpolation *interp,
    const EcsWorld *world,
    ComponentTypeId transform_type)
{
    if (interp == NULL || world == NULL || transform_type == ECS_INVALID_COMPONENT_TYPE_ID) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (transform_type >= world->component_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = RENDER_INTERPOLATION_SZ_ZERO; i < interp->capacity; i += RENDER_INTERPOLATION_SZ_ONE) {
        RenderInterpolationSlot *slot = &interp->slots[i];
        if (!slot->is_active) {
            continue;
        }
        if (!ecs_world_is_alive(world, slot->entity)) {
            slot->is_active = false;
            interp->active_count -= RENDER_INTERPOLATION_SZ_ONE;
            continue;
        }
        const Transform3D *cur = (const Transform3D *)ecs_world_get(world, slot->entity, transform_type);
        if (cur == NULL) {
            slot->is_active = false;
            interp->active_count -= RENDER_INTERPOLATION_SZ_ONE;
            continue;
        }
        slot->curr_pose = *cur;
    }
    const EcsSparseSet *set = &world->sparse_sets[transform_type];
    for (size_t i = RENDER_INTERPOLATION_SZ_ZERO; i < set->dense_count; i += RENDER_INTERPOLATION_SZ_ONE) {
        EntityId ent = set->dense_entities[i];
        if (!entity_id_is_valid(ent)) {
            continue;
        }
        EngineResult res = ensure_capacity(interp, (size_t)ent.index + RENDER_INTERPOLATION_SZ_ONE);
        if (engine_result_is_error(res)) {
            return res;
        }
        RenderInterpolationSlot *slot = &interp->slots[ent.index];
        if (!slot->is_active || slot->entity.generation != ent.generation) {
            const Transform3D *cur = (const Transform3D *)ecs_world_get(world, ent, transform_type);
            if (cur != NULL) {
                slot->entity = ent;
                slot->prev_pose = *cur;
                slot->curr_pose = *cur;
                slot->is_active = true;
                interp->active_count += RENDER_INTERPOLATION_SZ_ONE;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult render_interpolation_snap_entity(
    RenderInterpolation *interp,
    EntityId entity,
    const Transform3D *pose)
{
    if (interp == NULL || !entity_id_is_valid(entity) || pose == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = ensure_capacity(interp, (size_t)entity.index + RENDER_INTERPOLATION_SZ_ONE);
    if (engine_result_is_error(res)) {
        return res;
    }
    RenderInterpolationSlot *slot = &interp->slots[entity.index];
    slot->entity = entity;
    slot->prev_pose = *pose;
    slot->curr_pose = *pose;
    if (!slot->is_active) {
        slot->is_active = true;
        interp->active_count += RENDER_INTERPOLATION_SZ_ONE;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult render_interpolation_evaluate(
    const RenderInterpolation *interp,
    EntityId entity,
    const Transform3D *fallback_pose,
    float alpha,
    Transform3D *out_pose)
{
    if (out_pose == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float t = alpha;
    if (t < RENDER_INTERPOLATION_F32_ZERO) {
        t = RENDER_INTERPOLATION_F32_ZERO;
    }
    if (t > RENDER_INTERPOLATION_F32_ONE) {
        t = RENDER_INTERPOLATION_F32_ONE;
    }
    if (interp != NULL && interp->slots != NULL &&
        entity_id_is_valid(entity) &&
        (size_t)entity.index < interp->capacity) {
        const RenderInterpolationSlot *slot = &interp->slots[entity.index];
        if (slot->is_active && slot->entity.generation == entity.generation) {
            out_pose->position = vec3_lerp(slot->prev_pose.position, slot->curr_pose.position, t);
            out_pose->scale = vec3_lerp(slot->prev_pose.scale, slot->curr_pose.scale, t);
            out_pose->rotation = quat_slerp(slot->prev_pose.rotation, slot->curr_pose.rotation, t);
            return ENGINE_RESULT_OK;
        }
    }
    if (fallback_pose != NULL) {
        *out_pose = *fallback_pose;
        return ENGINE_RESULT_OK;
    }
    out_pose->position = vec3_create(
        RENDER_INTERPOLATION_F32_ZERO,
        RENDER_INTERPOLATION_F32_ZERO,
        RENDER_INTERPOLATION_F32_ZERO);
    out_pose->rotation = quat_identity();
    out_pose->scale = vec3_create(
        RENDER_INTERPOLATION_F32_ONE,
        RENDER_INTERPOLATION_F32_ONE,
        RENDER_INTERPOLATION_F32_ONE);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD bool render_interpolation_has_entity(
    const RenderInterpolation *interp,
    EntityId entity)
{
    if (interp == NULL || interp->slots == NULL || !entity_id_is_valid(entity)) {
        return false;
    }
    if ((size_t)entity.index >= interp->capacity) {
        return false;
    }
    const RenderInterpolationSlot *slot = &interp->slots[entity.index];
    return slot->is_active && (slot->entity.generation == entity.generation);
}

ENGINE_NODISCARD size_t render_interpolation_active_count(
    const RenderInterpolation *interp)
{
    return (interp != NULL) ? interp->active_count : RENDER_INTERPOLATION_SZ_ZERO;
}

ENGINE_NODISCARD size_t render_interpolation_capacity(
    const RenderInterpolation *interp)
{
    return (interp != NULL) ? interp->capacity : RENDER_INTERPOLATION_SZ_ZERO;
}
