#ifndef TESTS_MATH_TEST_SCALAR_OPS_DEFS_H
#define TESTS_MATH_TEST_SCALAR_OPS_DEFS_H

#include <stdint.h>

#define TEST_SCALAR_OPS_SUITE_NAME "math.scalar_ops"
#define TEST_CASE_SCALAR_OPS_MIN_MAX_CLAMP "scalar_ops_min_max_clamp_lerp"
#define TEST_CASE_SCALAR_OPS_ANGLES_AND_SMOOTH "scalar_ops_angles_and_smoothstep"

#define TEST_SCALAR_VAL_A (3.0f)
#define TEST_SCALAR_VAL_B (7.0f)
#define TEST_SCALAR_VAL_MID (5.0f)
#define TEST_SCALAR_VAL_LOW (1.0f)
#define TEST_SCALAR_VAL_HIGH (10.0f)
#define TEST_SCALAR_LERP_HALF (0.5f)
#define TEST_SCALAR_LERP_EXPECTED (5.0f)

#define TEST_SCALAR_DEG_180 (180.0f)
#define TEST_SCALAR_DEG_90 (90.0f)
#define TEST_SCALAR_TOLERANCE (0.0001f)

#define TEST_SCALAR_SMOOTH_EDGE0 (0.0f)
#define TEST_SCALAR_SMOOTH_EDGE1 (10.0f)
#define TEST_SCALAR_SMOOTH_X (5.0f)
#define TEST_SCALAR_SMOOTH_EXPECTED (0.5f)

#endif
