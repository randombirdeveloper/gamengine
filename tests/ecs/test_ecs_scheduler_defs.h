#ifndef TESTS_ECS_TEST_ECS_SCHEDULER_DEFS_H
#define TESTS_ECS_TEST_ECS_SCHEDULER_DEFS_H

#define TEST_ECS_SCHEDULER_SUITE_NAME "ecs.scheduler"
#define TEST_CASE_SCHEDULER_ORDER "scheduler_order"
#define TEST_CASE_SCHEDULER_CMD_BARRIER "scheduler_cmd_barrier"

#define TEST_SCHEDULER_CMD_CAP (128U)
#define TEST_SCHEDULER_WORLD_CAP (16U)

#define TEST_ORDER_FIRST (10U)
#define TEST_ORDER_SECOND (20U)
#define TEST_ORDER_THIRD (30U)

#define TEST_LOG_CAPACITY (16U)

#define TEST_SCHED_INDEX_ZERO ((size_t)0U)
#define TEST_SCHED_INDEX_ONE ((size_t)1U)
#define TEST_SCHED_INDEX_TWO ((size_t)2U)
#define TEST_SCHED_COUNT_ZERO ((size_t)0U)
#define TEST_SCHED_COUNT_ONE ((size_t)1U)
#define TEST_SCHED_COUNT_THREE ((size_t)3U)
#define TEST_SCHED_STEP_ONE ((size_t)1U)

typedef struct SchedulerOrderLog {
    uint32_t step_ids[TEST_LOG_CAPACITY];
    size_t count;
} SchedulerOrderLog;

typedef struct SchedTestComp {
    int value;
} SchedTestComp;

#endif
