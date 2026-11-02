#ifndef MATH_RAY3_H
#define MATH_RAY3_H

#include "math/math_defs.h"

typedef struct Ray3AabbContact {
    double entry;
    double exit;
    Vec3 normal;
} Ray3AabbContact;

Ray3 ray3_create(Vec3 origin, Vec3 direction);
Vec3 ray3_at(Ray3 ray, float distance);
bool ray3_intersect_plane(Ray3 ray, Plane3 plane, float *out_t);
bool ray3_intersect_aabb(Ray3 ray, AABB3 box, float *out_t_min, float *out_t_max);
bool ray3_intersect_aabb_contact(Ray3 ray, AABB3 box, bool include_boundary, Ray3AabbContact *out_contact);
bool ray3_intersect_sphere(Ray3 ray, Vec3 sphere_center, float radius, float *out_t);

#endif
