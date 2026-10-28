#ifndef TESTS_ECS_TEST_ECS_SPARSE_SET_DEFS_H
#define TESTS_ECS_TEST_ECS_SPARSE_SET_DEFS_H

#define TEST_ECS_SPARSE_SET_SUITE_NAME "ecs.sparse_set"
#define TEST_CASE_SPARSE_SET_ADD_REMOVE "sparse_set_add_remove"
#define TEST_CASE_SPARSE_SET_PAGING_TAG "sparse_set_paging_tag"

#define TEST_SPARSE_SET_INITIAL_CAP (4U)
#define TEST_SPARSE_LARGE_INDEX_A (2050U)
#define TEST_SPARSE_LARGE_INDEX_B (5000U)
#define TEST_SPARSE_VAL_A (42)
#define TEST_SPARSE_VAL_B (99)
#define TEST_SPARSE_VAL_C (777)
#define TEST_SPARSE_COUNT_THREE ((size_t)3U)
#define TEST_SPARSE_COUNT_TWO ((size_t)2U)
#define TEST_SPARSE_COUNT_ONE ((size_t)1U)

typedef struct TestPositionComponent {
    float x;
    float y;
    float z;
} TestPositionComponent;

#endif
