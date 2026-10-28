#ifndef MATH_AABB3_H
#define MATH_AABB3_H

#include "math/math_defs.h"

AABB3 aabb3_create(Vec3 min, Vec3 max);
AABB3 aabb3_from_center_extents(Vec3 center, Vec3 half_extents);
Vec3 aabb3_center(AABB3 box);
Vec3 aabb3_extents(AABB3 box);
Vec3 aabb3_half_extents(AABB3 box);
bool aabb3_contains_point(AABB3 box, Vec3 point);
bool aabb3_contains_aabb(AABB3 container, AABB3 target);
bool aabb3_intersects(AABB3 a, AABB3 b);
AABB3 aabb3_merge(AABB3 a, AABB3 b);
AABB3 aabb3_expand_point(AABB3 box, Vec3 point);
AABB3 aabb3_transform(AABB3 box, Mat4 transform);

#endif
