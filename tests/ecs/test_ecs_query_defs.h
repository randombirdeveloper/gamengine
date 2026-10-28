#ifndef TESTS_ECS_TEST_ECS_QUERY_DEFS_H
#define TESTS_ECS_TEST_ECS_QUERY_DEFS_H

#define TEST_ECS_QUERY_SUITE_NAME "ecs.query"
#define TEST_CASE_QUERY_MULTI_INCLUDE "query_multi_include"
#define TEST_CASE_QUERY_EXCLUDE_AND_DRIVER "query_exclude_and_driver"

#define TEST_QUERY_WORLD_CAP (16U)
#define TEST_QUERY_ENTITY_COUNT (10U)

#define TEST_QUERY_COUNT_ZERO ((size_t)0U)
#define TEST_QUERY_COUNT_ONE ((size_t)1U)
#define TEST_QUERY_COUNT_TWO ((size_t)2U)

#define TEST_QUERY_POS_X (1.0f)
#define TEST_QUERY_POS_Y (2.0f)
#define TEST_QUERY_VEL_X (3.0f)
#define TEST_QUERY_VEL_Y (4.0f)
#define TEST_QUERY_POS2_X (10.0f)
#define TEST_QUERY_POS2_Y (20.0f)

typedef struct QueryTestPosition {
    float x;
    float y;
} QueryTestPosition;

typedef struct QueryTestVelocity {
    float vx;
    float vy;
} QueryTestVelocity;

#endif
