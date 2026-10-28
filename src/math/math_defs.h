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

#endif
