#include "physics/physics_3d/narrowphase_3d.h"
#include "math/quat.h"
#include <math.h>
#include <string.h>

static float math_fclamp(float val, float min_val, float max_val)
{
    if (val < min_val) { return min_val; }
    if (val > max_val) { return max_val; }
    return val;
}

ENGINE_NODISCARD EngineResult narrowphase_3d_sphere_vs_sphere(
    Vec3 center_a, float radius_a, Vec3 center_b, float radius_b, ContactManifold3D *out_manifold)
{
    if (out_manifold == NULL || radius_a <= PHYSICS_3D_FLOAT_ZERO || radius_b <= PHYSICS_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_manifold, (int)PHYSICS_3D_U32_ZERO, sizeof(ContactManifold3D));
    Vec3 delta = vec3_sub(center_b, center_a);
    float dist_sq = vec3_length_sq(delta);
    float r_sum = radius_a + radius_b;
    if (dist_sq > r_sum * r_sum) { return ENGINE_RESULT_OK; }

    float dist = sqrtf(dist_sq);
    if (dist < PHYSICS_3D_EPSILON) {
        out_manifold->normal = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE, PHYSICS_3D_FLOAT_ZERO);
        out_manifold->penetration = r_sum;
        out_manifold->point = center_a;
    } else {
        out_manifold->normal = vec3_scale(delta, PHYSICS_3D_FLOAT_ONE / dist);
        out_manifold->penetration = r_sum - dist;
        out_manifold->point = vec3_add(center_a, vec3_scale(out_manifold->normal, radius_a - out_manifold->penetration * PHYSICS_3D_FLOAT_HALF));
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult narrowphase_3d_sphere_vs_box(
    Vec3 sphere_center, float radius, Vec3 box_center, Vec3 box_half_ext, ContactManifold3D *out_manifold)
{
    if (out_manifold == NULL || radius <= PHYSICS_3D_FLOAT_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(out_manifold, (int)PHYSICS_3D_U32_ZERO, sizeof(ContactManifold3D));
    Vec3 min_pt = vec3_sub(box_center, box_half_ext);
    Vec3 max_pt = vec3_add(box_center, box_half_ext);
    Vec3 closest = vec3_create(math_fclamp(sphere_center.x, min_pt.x, max_pt.x),
        math_fclamp(sphere_center.y, min_pt.y, max_pt.y), math_fclamp(sphere_center.z, min_pt.z, max_pt.z));
    Vec3 delta = vec3_sub(closest, sphere_center);
    float dist_sq = vec3_length_sq(delta);
    if (dist_sq > radius * radius) { return ENGINE_RESULT_OK; }

    float dist = sqrtf(dist_sq);
    if (dist < PHYSICS_3D_EPSILON) {
        Vec3 local = vec3_sub(sphere_center, box_center);
        if (vec3_length_sq(local) > PHYSICS_3D_EPSILON && box_half_ext.x > PHYSICS_3D_FLOAT_ZERO &&
            box_half_ext.y > PHYSICS_3D_FLOAT_ZERO && box_half_ext.z > PHYSICS_3D_FLOAT_ZERO) {
            float dx = box_half_ext.x - fabsf(local.x);
            float dy = box_half_ext.y - fabsf(local.y);
            float dz = box_half_ext.z - fabsf(local.z);
            if (dx <= dy && dx <= dz) {
                float sx = local.x > PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_NEG_ONE : PHYSICS_3D_FLOAT_ONE;
                out_manifold->normal = vec3_create(sx, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
                out_manifold->penetration = radius + dx;
            } else if (dy <= dz) {
                float sy = local.y > PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_NEG_ONE : PHYSICS_3D_FLOAT_ONE;
                out_manifold->normal = vec3_create(PHYSICS_3D_FLOAT_ZERO, sy, PHYSICS_3D_FLOAT_ZERO);
                out_manifold->penetration = radius + dy;
            } else {
                float sz = local.z > PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_NEG_ONE : PHYSICS_3D_FLOAT_ONE;
                out_manifold->normal = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, sz);
                out_manifold->penetration = radius + dz;
            }
        } else {
            out_manifold->normal = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE, PHYSICS_3D_FLOAT_ZERO);
            out_manifold->penetration = radius;
        }
        out_manifold->point = closest;
    } else {
        out_manifold->normal = vec3_scale(delta, PHYSICS_3D_FLOAT_ONE / dist);
        out_manifold->penetration = radius - dist;
        out_manifold->point = closest;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult narrowphase_3d_box_vs_box(
    Vec3 center_a, Vec3 half_ext_a, Vec3 center_b, Vec3 half_ext_b, ContactManifold3D *out_manifold)
{
    if (out_manifold == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(out_manifold, (int)PHYSICS_3D_U32_ZERO, sizeof(ContactManifold3D));
    Vec3 delta = vec3_sub(center_b, center_a);
    float overlap_x = (half_ext_a.x + half_ext_b.x) - fabsf(delta.x);
    float overlap_y = (half_ext_a.y + half_ext_b.y) - fabsf(delta.y);
    float overlap_z = (half_ext_a.z + half_ext_b.z) - fabsf(delta.z);
    if (overlap_x <= PHYSICS_3D_FLOAT_ZERO || overlap_y <= PHYSICS_3D_FLOAT_ZERO || overlap_z <= PHYSICS_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_OK;
    }
    if (overlap_x < overlap_y && overlap_x < overlap_z) {
        float sx = delta.x < PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_NEG_ONE : PHYSICS_3D_FLOAT_ONE;
        out_manifold->penetration = overlap_x;
        out_manifold->normal = vec3_create(sx, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
    } else if (overlap_y < overlap_z) {
        float sy = delta.y < PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_NEG_ONE : PHYSICS_3D_FLOAT_ONE;
        out_manifold->penetration = overlap_y;
        out_manifold->normal = vec3_create(PHYSICS_3D_FLOAT_ZERO, sy, PHYSICS_3D_FLOAT_ZERO);
    } else {
        float sz = delta.z < PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_NEG_ONE : PHYSICS_3D_FLOAT_ONE;
        out_manifold->penetration = overlap_z;
        out_manifold->normal = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, sz);
    }
    out_manifold->point = vec3_scale(vec3_add(center_a, center_b), PHYSICS_3D_FLOAT_HALF);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult narrowphase_3d_raycast_sphere(
    Ray3 ray, Vec3 center, float radius, float max_dist, PhysicsRayHit3D *out_hit)
{
    if (out_hit == NULL || radius <= PHYSICS_3D_FLOAT_ZERO || max_dist <= PHYSICS_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_hit, (int)PHYSICS_3D_U32_ZERO, sizeof(PhysicsRayHit3D));
    float t = PHYSICS_3D_FLOAT_ZERO;
    if (!ray3_intersect_sphere(ray, center, radius, &t) || t < PHYSICS_3D_FLOAT_ZERO || t > max_dist) {
        return ENGINE_RESULT_OK;
    }
    out_hit->has_hit = true;
    out_hit->distance = t;
    out_hit->fraction = t / max_dist;
    out_hit->point = ray3_at(ray, t);
    out_hit->normal = vec3_normalize(vec3_sub(out_hit->point, center));
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult narrowphase_3d_raycast_box(
    Ray3 ray, Vec3 center, Vec3 half_ext, float max_dist, PhysicsRayHit3D *out_hit)
{
    if (out_hit == NULL || max_dist <= PHYSICS_3D_FLOAT_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    memset(out_hit, (int)PHYSICS_3D_U32_ZERO, sizeof(PhysicsRayHit3D));

    AABB3 box = aabb3_create(vec3_sub(center, half_ext), vec3_add(center, half_ext));
    float t_min = PHYSICS_3D_FLOAT_ZERO, t_max = PHYSICS_3D_FLOAT_ZERO;
    if (!ray3_intersect_aabb(ray, box, &t_min, &t_max) || t_min < PHYSICS_3D_FLOAT_ZERO || t_min > max_dist) {
        return ENGINE_RESULT_OK;
    }
    out_hit->has_hit = true;
    out_hit->distance = t_min;
    out_hit->fraction = t_min / max_dist;
    out_hit->point = ray3_at(ray, t_min);

    Vec3 local_hit = vec3_sub(out_hit->point, center);
    float dx = fabsf(fabsf(local_hit.x) - half_ext.x);
    float dy = fabsf(fabsf(local_hit.y) - half_ext.y);
    float dz = fabsf(fabsf(local_hit.z) - half_ext.z);
    if (dx < dy && dx < dz) {
        float sx = local_hit.x > PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_ONE : PHYSICS_3D_FLOAT_NEG_ONE;
        out_hit->normal = vec3_create(sx, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO);
    } else if (dy < dz) {
        float sy = local_hit.y > PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_ONE : PHYSICS_3D_FLOAT_NEG_ONE;
        out_hit->normal = vec3_create(PHYSICS_3D_FLOAT_ZERO, sy, PHYSICS_3D_FLOAT_ZERO);
    } else {
        float sz = local_hit.z > PHYSICS_3D_FLOAT_ZERO ? PHYSICS_3D_FLOAT_ONE : PHYSICS_3D_FLOAT_NEG_ONE;
        out_hit->normal = vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, sz);
    }
    return ENGINE_RESULT_OK;
}

static Vec3 closest_pt_on_segment(Vec3 p, Vec3 a, Vec3 b)
{
    Vec3 ab = vec3_sub(b, a);
    float len_sq = vec3_length_sq(ab);
    if (len_sq <= PHYSICS_3D_EPSILON) { return a; }
    float t = math_fclamp(vec3_dot(vec3_sub(p, a), ab) / len_sq, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE);
    return vec3_add(a, vec3_scale(ab, t));
}

static Vec3 eval_seg_obb_t(Vec3 la, Vec3 d, Vec3 he, float t, float *best_d2, float *best_c2, Vec3 *best_p)
{
    float tc = math_fclamp(t, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE);
    Vec3 p = vec3_add(la, vec3_scale(d, tc));
    Vec3 c = vec3_create(math_fclamp(p.x, -he.x, he.x), math_fclamp(p.y, -he.y, he.y), math_fclamp(p.z, -he.z, he.z));
    Vec3 diff = vec3_sub(p, c);
    float d2 = vec3_length_sq(diff), c2 = vec3_length_sq(p);
    if (d2 < *best_d2 - PHYSICS_3D_EPSILON || (fabsf(d2 - *best_d2) <= PHYSICS_3D_EPSILON && c2 < *best_c2)) {
        *best_d2 = d2;
        *best_c2 = c2;
        *best_p = p;
    }
    return diff;
}

static void eval_seg_obb_cand(Vec3 la, Vec3 d, Vec3 he, float t, float *best_d2, float *best_c2, Vec3 *best_p)
{
    float tc = math_fclamp(t, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE);
    Vec3 diff = eval_seg_obb_t(la, d, he, tc, best_d2, best_c2, best_p);
    float den = (fabsf(diff.x) > PHYSICS_3D_EPSILON ? d.x * d.x : PHYSICS_3D_FLOAT_ZERO) +
                (fabsf(diff.y) > PHYSICS_3D_EPSILON ? d.y * d.y : PHYSICS_3D_FLOAT_ZERO) +
                (fabsf(diff.z) > PHYSICS_3D_EPSILON ? d.z * d.z : PHYSICS_3D_FLOAT_ZERO);
    if (den > PHYSICS_3D_EPSILON) {
        eval_seg_obb_t(la, d, he, tc - vec3_dot(diff, d) / den, best_d2, best_c2, best_p);
    }
}

static float slab_root(float orig, float dir, float plane)
{
    return fabsf(dir) > PHYSICS_3D_EPSILON ? math_fclamp((plane - orig) / dir, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE) : PHYSICS_3D_FLOAT_ZERO;
}

static Vec3 closest_pt_segment_to_obb(Vec3 a, Vec3 b, Vec3 box_center, Quat box_rot, Vec3 half_ext)
{
    Quat inv_rot = quat_conjugate(box_rot);
    Vec3 la = quat_rotate_vec3(inv_rot, vec3_sub(a, box_center));
    Vec3 lb = quat_rotate_vec3(inv_rot, vec3_sub(b, box_center));
    Vec3 d = vec3_sub(lb, la);
    float ts[PHYSICS_3D_U32_EIGHT] = {PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE,
        slab_root(la.x, d.x, -half_ext.x), slab_root(la.x, d.x, half_ext.x),
        slab_root(la.y, d.y, -half_ext.y), slab_root(la.y, d.y, half_ext.y),
        slab_root(la.z, d.z, -half_ext.z), slab_root(la.z, d.z, half_ext.z)};
    float best_d2 = PHYSICS_3D_FLOAT_HUGE, best_c2 = PHYSICS_3D_FLOAT_HUGE;
    Vec3 best_local = la;
    for (uint32_t i = PHYSICS_3D_U32_ZERO; i < PHYSICS_3D_U32_EIGHT; i += PHYSICS_3D_U32_ONE) {
        for (uint32_t j = i; j < PHYSICS_3D_U32_EIGHT; j += PHYSICS_3D_U32_ONE) {
            eval_seg_obb_cand(la, d, half_ext, (ts[i] + ts[j]) * PHYSICS_3D_FLOAT_HALF, &best_d2, &best_c2, &best_local);
        }
    }
    return vec3_add(box_center, quat_rotate_vec3(box_rot, best_local));
}

static void shape_segment_endpoints(Vec3 center, Quat rot, ColliderShape3D shape, float height, Vec3 *out_p0, Vec3 *out_p1)
{
    Vec3 axis = quat_rotate_vec3(rot, vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ONE, PHYSICS_3D_FLOAT_ZERO));
    float half_h = (shape == COLLIDER_SHAPE_3D_CAPSULE) ? (height * PHYSICS_3D_FLOAT_HALF) : PHYSICS_3D_FLOAT_ZERO;
    *out_p0 = vec3_sub(center, vec3_scale(axis, half_h));
    *out_p1 = vec3_add(center, vec3_scale(axis, half_h));
}

static EngineResult collide_sphere_vs_obb(
    Vec3 sphere_center, float radius, Vec3 box_center, Quat box_rot, Vec3 box_half_ext, ContactManifold3D *out_manifold)
{
    Quat inv_rot = quat_conjugate(box_rot);
    Vec3 local_s = quat_rotate_vec3(inv_rot, vec3_sub(sphere_center, box_center));
    EngineResult res = narrowphase_3d_sphere_vs_box(local_s, radius, vec3_zero(), box_half_ext, out_manifold);
    if (engine_result_is_ok(res) && out_manifold->penetration > PHYSICS_3D_FLOAT_ZERO) {
        out_manifold->normal = quat_rotate_vec3(box_rot, out_manifold->normal);
        out_manifold->point = vec3_add(box_center, quat_rotate_vec3(box_rot, out_manifold->point));
    }
    return res;
}

static Vec3 rotated_box_extents(Vec3 half_ext, Quat rot)
{
    Vec3 ax = quat_rotate_vec3(rot, vec3_create(half_ext.x, PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO));
    Vec3 ay = quat_rotate_vec3(rot, vec3_create(PHYSICS_3D_FLOAT_ZERO, half_ext.y, PHYSICS_3D_FLOAT_ZERO));
    Vec3 az = quat_rotate_vec3(rot, vec3_create(PHYSICS_3D_FLOAT_ZERO, PHYSICS_3D_FLOAT_ZERO, half_ext.z));
    return vec3_create(fabsf(ax.x) + fabsf(ay.x) + fabsf(az.x),
        fabsf(ax.y) + fabsf(ay.y) + fabsf(az.y), fabsf(ax.z) + fabsf(ay.z) + fabsf(az.z));
}

ENGINE_NODISCARD EngineResult narrowphase_3d_collide(
    const Collider3DComponent *col_a, const Transform3D *trans_a,
    const Collider3DComponent *col_b, const Transform3D *trans_b, ContactManifold3D *out_manifold)
{
    if (col_a == NULL || trans_a == NULL || col_b == NULL || trans_b == NULL || out_manifold == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_manifold, (int)PHYSICS_3D_U32_ZERO, sizeof(ContactManifold3D));

    Vec3 center_a = transform3d_transform_point(trans_a, col_a->center_offset);
    Vec3 center_b = transform3d_transform_point(trans_b, col_b->center_offset);
    Vec3 a0 = {0}, a1 = {0}, b0 = {0}, b1 = {0};
    shape_segment_endpoints(center_a, trans_a->rotation, col_a->shape, col_a->height, &a0, &a1);
    shape_segment_endpoints(center_b, trans_b->rotation, col_b->shape, col_b->height, &b0, &b1);
    EngineResult res = ENGINE_RESULT_OK;

    if (col_a->shape != COLLIDER_SHAPE_3D_BOX && col_b->shape != COLLIDER_SHAPE_3D_BOX) {
        Vec3 ca = closest_pt_on_segment(center_b, a0, a1);
        Vec3 cb = closest_pt_on_segment(ca, b0, b1);
        ca = closest_pt_on_segment(cb, a0, a1);
        res = narrowphase_3d_sphere_vs_sphere(ca, col_a->radius, cb, col_b->radius, out_manifold);
    } else if (col_a->shape != COLLIDER_SHAPE_3D_BOX && col_b->shape == COLLIDER_SHAPE_3D_BOX) {
        Vec3 ca = closest_pt_segment_to_obb(a0, a1, center_b, trans_b->rotation, col_b->half_extents);
        res = collide_sphere_vs_obb(ca, col_a->radius, center_b, trans_b->rotation, col_b->half_extents, out_manifold);
    } else if (col_a->shape == COLLIDER_SHAPE_3D_BOX && col_b->shape != COLLIDER_SHAPE_3D_BOX) {
        Vec3 cb = closest_pt_segment_to_obb(b0, b1, center_a, trans_a->rotation, col_a->half_extents);
        res = collide_sphere_vs_obb(cb, col_b->radius, center_a, trans_a->rotation, col_a->half_extents, out_manifold);
        if (engine_result_is_ok(res) && out_manifold->penetration > PHYSICS_3D_FLOAT_ZERO) {
            out_manifold->normal = vec3_sub(vec3_zero(), out_manifold->normal);
        }
    } else {
        Vec3 ext_a = rotated_box_extents(col_a->half_extents, trans_a->rotation);
        Vec3 ext_b = rotated_box_extents(col_b->half_extents, trans_b->rotation);
        res = narrowphase_3d_box_vs_box(center_a, ext_a, center_b, ext_b, out_manifold);
    }

    if (engine_result_is_ok(res) && out_manifold->penetration > PHYSICS_3D_FLOAT_ZERO) {
        out_manifold->friction = sqrtf(col_a->friction * col_b->friction);
        out_manifold->restitution = col_a->restitution > col_b->restitution ? col_a->restitution : col_b->restitution;
        out_manifold->is_trigger = col_a->is_trigger || col_b->is_trigger;
    }
    return res;
}
