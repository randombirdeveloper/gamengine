#include "game/fps_hospital_motion.h"
#include <float.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion_defs.h"

typedef struct FpsMotionContact {
    double fraction;
    Vec3 normal;
} FpsMotionContact;

static bool intersect_solid(Vec3 start, Vec3 delta, AABB3 solid, float radius, FpsMotionContact *contact)
{
    solid.min = vec3_create(solid.min.x - radius, -FLT_MAX, solid.min.z - radius);
    solid.max = vec3_create(solid.max.x + radius, FLT_MAX, solid.max.z + radius);
    Ray3 ray = {start, delta};
    Ray3AabbContact hit = {0};
    if (!ray3_intersect_aabb_contact(ray, solid, false, &hit) || hit.entry < DOUBLE_ZERO ||
        hit.exit <= DOUBLE_ZERO || hit.entry > contact->fraction) { return false; }
    contact->fraction = hit.entry;
    contact->normal = hit.normal;
    return true;
}

static EngineResult find_contact(const FpsHospital *hospital, Vec3 start, Vec3 delta,
    float radius, FpsMotionContact *contact)
{
    for (uint32_t room = U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += U32_ONE) {
        AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
        size_t count = SIZE_ZERO;
        EngineResult status = fps_hospital_room_solids(hospital, room, solids, &count);
        if (status != ENGINE_RESULT_OK) { return status; }
        for (size_t index = FPS_HOSPITAL_WALL_START; index < count; index += SIZE_ONE) {
            (void)intersect_solid(start, delta, solids[index], radius, contact);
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
        if (contact.normal.x != FPS_F32_ZERO) { remaining.x = FPS_F32_ZERO; }
        if (contact.normal.z != FPS_F32_ZERO) { remaining.z = FPS_F32_ZERO; }
    }
    position.y = desired.y;
    return fps_hospital_check_wall_collision(hospital, position, effective_radius, out_position);
}
