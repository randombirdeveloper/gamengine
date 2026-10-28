#ifndef MATH_MATH_DEFS_H
#define MATH_MATH_DEFS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define MATH_PI_F32 (3.14159265358979323846f)
#define MATH_TWO_PI_F32 (6.28318530717958647692f)
#define MATH_HALF_PI_F32 (1.57079632679489661923f)
#define MATH_DEG_TO_RAD_F32 (0.01745329251994329577f)
#define MATH_RAD_TO_DEG_F32 (57.2957795130823208768f)
#define MATH_EPSILON_F32 (0.00001f)
#define MATH_ZERO_F32 (0.0f)
#define MATH_ONE_F32 (1.0f)
#define MATH_HALF_F32 (0.5f)
#define MATH_TWO_F32 (2.0f)
#define MATH_THREE_F32 (3.0f)
#define MATH_NEGATIVE_ONE_F32 (-1.0f)

#define PCG32_DEFAULT_STATE (0x853c49e6748fea9bULL)
#define PCG32_DEFAULT_INC (0xda3e39cb94b95bdbULL)
#define PCG32_MULTIPLIER (6364136223846793005ULL)
#define PCG32_ROT_SHIFT (18U)
#define PCG32_ROT_MASK (0x1fU)
#define PCG32_XSH_SHIFT (27U)
#define PCG32_ROT_OFFSET (59U)
#define PCG32_ROTATE_BITS (32U)
#define PCG32_INIT_ADVANCE (1ULL)
#define PCG32_ONE_ULL (1ULL)
#define PCG32_FLOAT_SCALE (2.3283064365386963e-10f)

#define MAT4_SIZE (16)
#define MAT4_ROW_COUNT (4)
#define MAT4_COL_COUNT (4)

#define MAT4_IDX_0 (0)
#define MAT4_IDX_1 (1)
#define MAT4_IDX_2 (2)
#define MAT4_IDX_3 (3)
#define MAT4_IDX_4 (4)
#define MAT4_IDX_5 (5)
#define MAT4_IDX_6 (6)
#define MAT4_IDX_7 (7)
#define MAT4_IDX_8 (8)
#define MAT4_IDX_9 (9)
#define MAT4_IDX_10 (10)
#define MAT4_IDX_11 (11)
#define MAT4_IDX_12 (12)
#define MAT4_IDX_13 (13)
#define MAT4_IDX_14 (14)
#define MAT4_IDX_15 (15)

#define FRUSTUM_PLANE_COUNT (6)
#define FRUSTUM_PLANE_LEFT (0)
#define FRUSTUM_PLANE_RIGHT (1)
#define FRUSTUM_PLANE_BOTTOM (2)
#define FRUSTUM_PLANE_TOP (3)
#define FRUSTUM_PLANE_NEAR (4)
#define FRUSTUM_PLANE_FAR (5)

#define RAY3_T_MIN_INIT (-1000000.0f)
#define RAY3_T_MAX_INIT (1000000.0f)
#define RAY3_AXIS_COUNT (3)

#define SLERP_THRESHOLD_F32 (0.9995f)

typedef struct Vec2 {
    float x;
    float y;
} Vec2;

typedef struct Vec3 {
    float x;
    float y;
    float z;
} Vec3;

typedef struct Vec4 {
    float x;
    float y;
    float z;
    float w;
} Vec4;

typedef struct Quat {
    float x;
    float y;
    float z;
    float w;
} Quat;

typedef struct Mat4 {
    float m[MAT4_SIZE];
} Mat4;

typedef struct AABB3 {
    Vec3 min;
    Vec3 max;
} AABB3;

typedef struct Ray3 {
    Vec3 origin;
    Vec3 direction;
} Ray3;

typedef struct Plane3 {
    Vec3 normal;
    float distance;
} Plane3;

typedef struct Frustum {
    Plane3 planes[FRUSTUM_PLANE_COUNT];
} Frustum;

typedef struct Transform3D {
    Vec3 position;
    Quat rotation;
    Vec3 scale;
} Transform3D;

typedef struct Pose2D {
    Vec2 position;
    float rotation_rad;
    Vec2 scale;
    float z_order;
} Pose2D;

#endif
