#ifndef MATH_FRUSTUM_H
#define MATH_FRUSTUM_H

#include "math/math_defs.h"

Frustum frustum_from_view_proj(Mat4 vp);
bool frustum_contains_point(const Frustum *frustum, Vec3 point);
bool frustum_contains_sphere(const Frustum *frustum, Vec3 center, float radius);
bool frustum_contains_aabb(const Frustum *frustum, AABB3 box);

#endif
