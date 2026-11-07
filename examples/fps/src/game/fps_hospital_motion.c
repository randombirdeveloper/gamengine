#include "game/fps_hospital_motion.h"
#include <float.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion_defs.h"
#include "game/fps_surface_query.h"

typedef struct FpsMotionContact {
    double fraction;
    Vec3 normal;
} FpsMotionContact;

static bool intersect_broadphase(Vec3 start, Vec3 delta, AABB3 solid, float radius, double max_fraction, Ray3AabbContact *out_hit)
{
    solid.min = vec3_create(solid.min.x - radius, -FLT_MAX, solid.min.z - radius);
    solid.max = vec3_create(solid.max.x + radius, FLT_MAX, solid.max.z + radius);
    Ray3 ray = {start, delta};
    if (!ray3_intersect_aabb_contact(ray, solid, false, out_hit) || out_hit->entry < DOUBLE_ZERO ||
        out_hit->exit <= DOUBLE_ZERO || out_hit->entry > max_fraction) {
        return false;
    }
    return true;
}

static EngineResult find_contact(const FpsHospital *hospital, Vec3 start, Vec3 delta,
    float radius, FpsMotionContact *contact)
{
    for (uint32_t room = U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += U32_ONE) {
        const FpsHospitalRoom *rm = &hospital->rooms[room];
        if (!isfinite(rm->center.x) || !isfinite(rm->center.y) || !isfinite(rm->center.z) ||
            !isfinite(rm->extents.x) || !isfinite(rm->extents.y) || !isfinite(rm->extents.z) ||
            rm->extents.x <= FPS_F32_ZERO || rm->extents.y <= FPS_F32_ZERO || rm->extents.z <= FPS_F32_ZERO) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        if (room != U32_ZERO || (!hospital->has_props && hospital->prop_instance_count == U32_ZERO)) {
            float margin = radius + FPS_ROOM_COLLISION_MARGIN + fabsf(delta.x) + fabsf(delta.z);
            if (fabsf(start.x - rm->center.x) > rm->extents.x + margin ||
                fabsf(start.z - rm->center.z) > rm->extents.z + margin) {
                continue;
            }
        }
        FpsSurfaceList list = {0};
        EngineResult status = fps_surface_query_room(hospital, room, &list);
        if (status != ENGINE_RESULT_OK) { return status; }
        for (size_t index = FPS_HOSPITAL_WALL_START; index < list.count; index += SIZE_ONE) {
            const FpsWorldSurface *surface = &list.entries[index];
            if ((surface->collision_mask & FPS_SURFACE_BLOCK_MOVE) == U32_ZERO) {
                continue;
            }
            Ray3AabbContact broad = {0};
            if (!intersect_broadphase(start, delta, surface->bounds, radius, contact->fraction, &broad)) {
                continue;
            }
            if (surface->kind == FPS_SURFACE_WALL) {
                contact->fraction = broad.entry;
                contact->normal = broad.normal;
            } else {
                (void)fps_hinged_object_sweep_obb(
                    start, delta, radius, surface->transform, surface->local_bounds,
                    &contact->fraction, &contact->normal);
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_hospital_resolve_movement(const FpsHospital *hospital,
    Vec3 start, Vec3 desired, float radius, Vec3 *out_position)
{
    if (hospital == NULL || out_position == NULL || !isfinite(radius) || radius < FPS_F32_ZERO ||
        radius >= (FPS_HOSPITAL_BOUND_MAX_X - FPS_HOSPITAL_BOUND_MIN_X) * FPS_F32_HALF ||
        radius >= (FPS_HOSPITAL_BOUND_MAX_Z - FPS_HOSPITAL_BOUND_MIN_Z) * FPS_F32_HALF ||
        !isfinite(desired.x) || !isfinite(desired.y) || !isfinite(desired.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 position = {0};
    EngineResult status = fps_hospital_check_wall_collision(hospital, start, radius, &position);
    if (status != ENGINE_RESULT_OK) { return status; }
    float effective_radius = fmaxf(radius, FPS_F32_HALF);
    Vec3 remaining = vec3_sub(desired, start);
    remaining.y = FPS_F32_ZERO;
    if (!isfinite(remaining.x) || !isfinite(remaining.z)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (remaining.x == FPS_F32_ZERO && remaining.z == FPS_F32_ZERO) {
        position.y = desired.y;
        *out_position = position;
        return ENGINE_RESULT_OK;
    }
    for (uint32_t iteration = U32_ZERO; iteration < FPS_MOTION_SLIDE_ITERATIONS; iteration += U32_ONE) {
        if (remaining.x == FPS_F32_ZERO && remaining.z == FPS_F32_ZERO) { break; }
        FpsMotionContact contact = {0};
        contact.fraction = (double)FPS_F32_ONE;
        status = find_contact(hospital, position, remaining, effective_radius, &contact);
        if (status != ENGINE_RESULT_OK) { return status; }
        float fraction = (float)contact.fraction;
        position = vec3_add(position, vec3_scale(remaining, fraction));
        remaining = vec3_scale(remaining, FPS_F32_ONE - fraction);
        if (fabsf(contact.normal.z) <= MATH_EPSILON_F32 && contact.normal.x != FPS_F32_ZERO) {
            remaining.x = FPS_F32_ZERO;
        } else if (fabsf(contact.normal.x) <= MATH_EPSILON_F32 && contact.normal.z != FPS_F32_ZERO) {
            remaining.z = FPS_F32_ZERO;
        } else {
            float into = vec3_dot(remaining, contact.normal);
            if (into < FPS_F32_ZERO) {
                remaining = vec3_sub(remaining, vec3_scale(contact.normal, into));
            }
        }
    }
    position.y = desired.y;
    return fps_hospital_check_wall_collision(hospital, position, effective_radius, out_position);
}
