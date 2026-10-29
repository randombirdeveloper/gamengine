#include "physics/physics_2d/narrowphase_2d.h"
#include <math.h>
#include <string.h>

static Vec2 narrowphase_rot(Vec2 v, float c, float s)
{
    return vec2_create((v.x * c) - (v.y * s), (v.x * s) + (v.y * c));
}

static void narrowphase_get_poly_world(
    const Collider2DComponent *shape,
    Vec2 pos,
    float rot,
    Vec2 *out_verts,
    Vec2 *out_normals,
    uint32_t *out_count)
{
    float c = cosf(rot);
    float s = sinf(rot);
    *out_count = shape->vertex_count;
    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < shape->vertex_count; ++i) {
        Vec2 local = vec2_add(shape->offset, shape->vertices[i]);
        out_verts[i] = vec2_add(pos, narrowphase_rot(local, c, s));
        out_normals[i] = narrowphase_rot(shape->normals[i], c, s);
    }
}

static void narrowphase_project(
    const Vec2 *verts,
    uint32_t count,
    Vec2 axis,
    float *out_min,
    float *out_max)
{
    float min_val = vec2_dot(verts[PHYSICS_2D_IDX_ZERO], axis);
    float max_val = min_val;
    for (uint32_t i = PHYSICS_2D_U32_ONE; i < count; ++i) {
        float val = vec2_dot(verts[i], axis);
        if (val < min_val) min_val = val;
        if (val > max_val) max_val = val;
    }
    *out_min = min_val;
    *out_max = max_val;
}

static bool narrowphase_test_axes(
    const Vec2 *verts_a, uint32_t count_a,
    const Vec2 *verts_b, uint32_t count_b,
    const Vec2 *normals, uint32_t normal_count,
    float *io_min_overlap, Vec2 *io_best_axis)
{
    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < normal_count; ++i) {
        Vec2 axis = normals[i];
        float min_a, max_a, min_b, max_b;
        narrowphase_project(verts_a, count_a, axis, &min_a, &max_a);
        narrowphase_project(verts_b, count_b, axis, &min_b, &max_b);
        if (min_a >= max_b || min_b >= max_a) return false;
        float overlap = fminf(max_a - min_b, max_b - min_a);
        if (overlap < *io_min_overlap) {
            *io_min_overlap = overlap;
            *io_best_axis = axis;
        }
    }
    return true;
}

static bool narrowphase_circle_circle(
    const Collider2DComponent *shape_a, Vec2 pos_a, float rot_a,
    const Collider2DComponent *shape_b, Vec2 pos_b, float rot_b,
    ContactManifold2D *manifold)
{
    Vec2 c_a = vec2_add(pos_a, narrowphase_rot(shape_a->offset, cosf(rot_a), sinf(rot_a)));
    Vec2 c_b = vec2_add(pos_b, narrowphase_rot(shape_b->offset, cosf(rot_b), sinf(rot_b)));
    Vec2 delta = vec2_sub(c_b, c_a);
    float dist_sq = vec2_length_sq(delta);
    float r_sum = shape_a->radius + shape_b->radius;
    if (dist_sq > r_sum * r_sum) return false;

    float dist = sqrtf(dist_sq);
    Vec2 normal = vec2_create(PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_FLOAT_ONE);
    float pen = r_sum - dist;
    if (dist > PHYSICS_2D_EPSILON) {
        normal = vec2_scale(delta, PHYSICS_2D_FLOAT_ONE / dist);
    }
    manifold->normal = normal;
    manifold->point_count = PHYSICS_2D_U32_ONE;
    manifold->points[PHYSICS_2D_IDX_ZERO] = vec2_add(c_a, vec2_scale(normal, shape_a->radius - (pen * PHYSICS_2D_FLOAT_HALF)));
    manifold->penetrations[PHYSICS_2D_IDX_ZERO] = pen;
    return true;
}

static bool narrowphase_poly_poly(
    const Collider2DComponent *shape_a, Vec2 pos_a, float rot_a,
    const Collider2DComponent *shape_b, Vec2 pos_b, float rot_b,
    ContactManifold2D *manifold)
{
    Vec2 verts_a[PHYSICS_2D_MAX_POLY_VERTS], normals_a[PHYSICS_2D_MAX_POLY_VERTS];
    Vec2 verts_b[PHYSICS_2D_MAX_POLY_VERTS], normals_b[PHYSICS_2D_MAX_POLY_VERTS];
    uint32_t count_a = PHYSICS_2D_U32_ZERO, count_b = PHYSICS_2D_U32_ZERO;
    narrowphase_get_poly_world(shape_a, pos_a, rot_a, verts_a, normals_a, &count_a);
    narrowphase_get_poly_world(shape_b, pos_b, rot_b, verts_b, normals_b, &count_b);

    float min_overlap = PHYSICS_2D_FLOAT_HUGE;
    Vec2 best_axis = vec2_zero();
    if (!narrowphase_test_axes(verts_a, count_a, verts_b, count_b, normals_a, count_a, &min_overlap, &best_axis) ||
        !narrowphase_test_axes(verts_a, count_a, verts_b, count_b, normals_b, count_b, &min_overlap, &best_axis)) {
        return false;
    }

    if (vec2_dot(vec2_sub(pos_b, pos_a), best_axis) < PHYSICS_2D_FLOAT_ZERO) {
        best_axis = vec2_scale(best_axis, -PHYSICS_2D_FLOAT_ONE);
    }
    manifold->normal = best_axis;
    manifold->point_count = PHYSICS_2D_U32_ONE;
    Vec2 deep_pt = verts_b[PHYSICS_2D_IDX_ZERO];
    float deep_val = vec2_dot(deep_pt, best_axis);
    for (uint32_t i = PHYSICS_2D_U32_ONE; i < count_b; ++i) {
        float val = vec2_dot(verts_b[i], best_axis);
        if (val < deep_val) {
            deep_val = val;
            deep_pt = verts_b[i];
        }
    }
    manifold->points[PHYSICS_2D_IDX_ZERO] = deep_pt;
    manifold->penetrations[PHYSICS_2D_IDX_ZERO] = min_overlap;
    return true;
}

static bool narrowphase_poly_circle(
    const Collider2DComponent *shape_poly, Vec2 pos_poly, float rot_poly,
    const Collider2DComponent *shape_circ, Vec2 pos_circ, float rot_circ,
    ContactManifold2D *manifold, bool flip)
{
    Vec2 verts[PHYSICS_2D_MAX_POLY_VERTS], normals[PHYSICS_2D_MAX_POLY_VERTS];
    uint32_t count = PHYSICS_2D_U32_ZERO;
    narrowphase_get_poly_world(shape_poly, pos_poly, rot_poly, verts, normals, &count);

    Vec2 c = vec2_add(pos_circ, narrowphase_rot(shape_circ->offset, cosf(rot_circ), sinf(rot_circ)));
    float max_sep = -PHYSICS_2D_FLOAT_HUGE;
    uint32_t best_edge = PHYSICS_2D_U32_ZERO;
    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < count; ++i) {
        float sep = vec2_dot(vec2_sub(c, verts[i]), normals[i]);
        if (sep > shape_circ->radius) return false;
        if (sep > max_sep) {
            max_sep = sep;
            best_edge = i;
        }
    }

    Vec2 edge_v1 = verts[best_edge];
    Vec2 edge_v2 = verts[(best_edge + PHYSICS_2D_U32_ONE) % count];
    Vec2 edge_dir = vec2_sub(edge_v2, edge_v1);
    float edge_len = vec2_length(edge_dir);
    if (edge_len > PHYSICS_2D_EPSILON) edge_dir = vec2_scale(edge_dir, PHYSICS_2D_FLOAT_ONE / edge_len);
    float proj = vec2_dot(vec2_sub(c, edge_v1), edge_dir);

    Vec2 normal, pt;
    float pen;
    if (proj <= PHYSICS_2D_FLOAT_ZERO) {
        Vec2 delta = vec2_sub(c, edge_v1);
        float d = vec2_length(delta);
        if (d > shape_circ->radius) return false;
        pen = shape_circ->radius - d;
        normal = (d > PHYSICS_2D_EPSILON) ? vec2_scale(delta, PHYSICS_2D_FLOAT_ONE / d) : normals[best_edge];
        pt = edge_v1;
    } else if (proj >= edge_len) {
        Vec2 delta = vec2_sub(c, edge_v2);
        float d = vec2_length(delta);
        if (d > shape_circ->radius) return false;
        pen = shape_circ->radius - d;
        normal = (d > PHYSICS_2D_EPSILON) ? vec2_scale(delta, PHYSICS_2D_FLOAT_ONE / d) : normals[best_edge];
        pt = edge_v2;
    } else {
        normal = normals[best_edge];
        pen = shape_circ->radius - max_sep;
        pt = vec2_sub(c, vec2_scale(normal, shape_circ->radius - (pen * PHYSICS_2D_FLOAT_HALF)));
    }

    if (flip) normal = vec2_scale(normal, -PHYSICS_2D_FLOAT_ONE);
    manifold->normal = normal;
    manifold->point_count = PHYSICS_2D_U32_ONE;
    manifold->points[PHYSICS_2D_IDX_ZERO] = pt;
    manifold->penetrations[PHYSICS_2D_IDX_ZERO] = pen;
    return true;
}

ENGINE_NODISCARD EngineResult narrowphase_2d_collide(
    const Collider2DComponent *shape_a, Vec2 pos_a, float rot_a,
    const Collider2DComponent *shape_b, Vec2 pos_b, float rot_b,
    ContactManifold2D *out_manifold, bool *out_has_contact)
{
    if (shape_a == NULL || shape_b == NULL || out_manifold == NULL || out_has_contact == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_manifold, (int)PHYSICS_2D_U32_ZERO, sizeof(ContactManifold2D));
    *out_has_contact = false;
    out_manifold->friction = sqrtf(shape_a->friction * shape_b->friction);
    out_manifold->restitution = fmaxf(shape_a->restitution, shape_b->restitution);

    if (shape_a->shape_type == COLLIDER_SHAPE_2D_CIRCLE && shape_b->shape_type == COLLIDER_SHAPE_2D_CIRCLE) {
        *out_has_contact = narrowphase_circle_circle(shape_a, pos_a, rot_a, shape_b, pos_b, rot_b, out_manifold);
    } else if (shape_a->shape_type == COLLIDER_SHAPE_2D_CIRCLE) {
        *out_has_contact = narrowphase_poly_circle(shape_b, pos_b, rot_b, shape_a, pos_a, rot_a, out_manifold, true);
    } else if (shape_b->shape_type == COLLIDER_SHAPE_2D_CIRCLE) {
        *out_has_contact = narrowphase_poly_circle(shape_a, pos_a, rot_a, shape_b, pos_b, rot_b, out_manifold, false);
    } else {
        *out_has_contact = narrowphase_poly_poly(shape_a, pos_a, rot_a, shape_b, pos_b, rot_b, out_manifold);
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult narrowphase_2d_raycast(
    const Collider2DComponent *collider, Vec2 pos, float rot,
    Ray3 ray, float max_dist, PhysicsRayHit3D *out_hit)
{
    if (collider == NULL || out_hit == NULL || max_dist <= PHYSICS_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_hit, (int)PHYSICS_2D_U32_ZERO, sizeof(PhysicsRayHit3D));
    out_hit->entity = ENTITY_ID_INVALID;

    Vec2 r_orig = vec2_create(ray.origin.x, ray.origin.y);
    Vec2 r_dir = vec2_create(ray.direction.x, ray.direction.y);
    float dir_len = vec2_length(r_dir);
    if (dir_len <= PHYSICS_2D_EPSILON) return ENGINE_RESULT_OK;
    r_dir = vec2_scale(r_dir, PHYSICS_2D_FLOAT_ONE / dir_len);

    if (collider->shape_type == COLLIDER_SHAPE_2D_CIRCLE) {
        Vec2 c = vec2_add(pos, narrowphase_rot(collider->offset, cosf(rot), sinf(rot)));
        Vec2 m = vec2_sub(r_orig, c);
        float b = vec2_dot(m, r_dir);
        float c_val = vec2_dot(m, m) - (collider->radius * collider->radius);
        if (c_val > PHYSICS_2D_FLOAT_ZERO && b > PHYSICS_2D_FLOAT_ZERO) return ENGINE_RESULT_OK;
        float disc = (b * b) - c_val;
        if (disc < PHYSICS_2D_FLOAT_ZERO) return ENGINE_RESULT_OK;
        float t = -b - sqrtf(disc);
        if (t < PHYSICS_2D_FLOAT_ZERO) t = PHYSICS_2D_FLOAT_ZERO;
        if (t > max_dist) return ENGINE_RESULT_OK;
        Vec2 hit_pt = vec2_add(r_orig, vec2_scale(r_dir, t));
        out_hit->point = vec3_create(hit_pt.x, hit_pt.y, PHYSICS_2D_FLOAT_ZERO);
        out_hit->normal = vec3_create(hit_pt.x - c.x, hit_pt.y - c.y, PHYSICS_2D_FLOAT_ZERO);
        out_hit->distance = t;
        out_hit->fraction = t / max_dist;
        out_hit->layer_index = collider->layer_index;
        out_hit->is_trigger = collider->is_trigger;
        out_hit->has_hit = true;
        return ENGINE_RESULT_OK;
    }

    Vec2 verts[PHYSICS_2D_MAX_POLY_VERTS], normals[PHYSICS_2D_MAX_POLY_VERTS];
    uint32_t count = PHYSICS_2D_U32_ZERO;
    narrowphase_get_poly_world(collider, pos, rot, verts, normals, &count);
    float t_enter = PHYSICS_2D_FLOAT_ZERO, t_exit = max_dist;
    Vec2 hit_normal = vec2_zero();

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < count; ++i) {
        float num = vec2_dot(vec2_sub(verts[i], r_orig), normals[i]);
        float den = vec2_dot(r_dir, normals[i]);
        if (fabsf(den) < PHYSICS_2D_EPSILON) {
            if (num < PHYSICS_2D_FLOAT_ZERO) return ENGINE_RESULT_OK;
        } else {
            float t = num / den;
            if (den < PHYSICS_2D_FLOAT_ZERO) {
                if (t > t_enter) { t_enter = t; hit_normal = normals[i]; }
            } else {
                if (t < t_exit) t_exit = t;
            }
            if (t_enter > t_exit) return ENGINE_RESULT_OK;
        }
    }

    if (t_enter <= max_dist) {
        Vec2 hit_pt = vec2_add(r_orig, vec2_scale(r_dir, t_enter));
        out_hit->point = vec3_create(hit_pt.x, hit_pt.y, PHYSICS_2D_FLOAT_ZERO);
        out_hit->normal = vec3_create(hit_normal.x, hit_normal.y, PHYSICS_2D_FLOAT_ZERO);
        out_hit->distance = t_enter;
        out_hit->fraction = t_enter / max_dist;
        out_hit->layer_index = collider->layer_index;
        out_hit->is_trigger = collider->is_trigger;
        out_hit->has_hit = true;
    }
    return ENGINE_RESULT_OK;
}
