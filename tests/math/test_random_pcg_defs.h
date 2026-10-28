#ifndef TESTS_MATH_TEST_RANDOM_PCG_DEFS_H
#define TESTS_MATH_TEST_RANDOM_PCG_DEFS_H

#include <stdint.h>
#include <stddef.h>

#define TEST_RANDOM_PCG_SUITE_NAME "math.random_pcg"
#define TEST_CASE_RANDOM_PCG_DETERMINISM "random_pcg_determinism_and_bounds"
#define TEST_CASE_RANDOM_PCG_FLOAT_RANGE "random_pcg_float_distribution_and_ranges"

#define TEST_PCG_SEED_A (42ULL)
#define TEST_PCG_SEQ_A (54ULL)
#define TEST_PCG_BOUND_100 ((uint32_t)100U)
#define TEST_PCG_SAMPLE_COUNT ((size_t)50U)

#define TEST_PCG_FLOAT_MIN (5.0f)
#define TEST_PCG_FLOAT_MAX (15.0f)

#endif
