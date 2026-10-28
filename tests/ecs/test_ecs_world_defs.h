#ifndef TESTS_ECS_TEST_ECS_WORLD_DEFS_H
#define TESTS_ECS_TEST_ECS_WORLD_DEFS_H

#define TEST_ECS_WORLD_SUITE_NAME "ecs.world"
#define TEST_CASE_WORLD_SPAWN_ATTACH "world_spawn_attach"
#define TEST_CASE_WORLD_DESPAWN_CLEANUP "world_despawn_cleanup"

#define TEST_WORLD_INITIAL_CAP (8U)
#define TEST_POS_X (100.0f)
#define TEST_POS_Y (200.0f)
#define TEST_POS_Z (300.0f)
#define TEST_VEL_X (1.0f)
#define TEST_VEL_Y (2.0f)
#define TEST_VEL_Z (3.0f)

#define TEST_WORLD_COUNT_TWO ((size_t)2U)
#define TEST_WORLD_COUNT_ONE ((size_t)1U)
#define TEST_WORLD_TOLERANCE (0.001f)

typedef struct TestPos {
    float x;
    float y;
    float z;
} TestPos;

typedef struct TestVel {
    float vx;
    float vy;
    float vz;
} TestVel;

#endif
