#include "ecs/test_ecs_scheduler.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ecs/ecs_scheduler.h"
#include "ecs/ecs_world.h"
#include "ecs/test_ecs_scheduler_defs.h"

static void log_step(SchedulerOrderLog *log, uint32_t step_id)
{
    if (log != NULL && log->count < TEST_LOG_CAPACITY) {
        log->step_ids[log->count] = step_id;
        log->count += TEST_SCHED_STEP_ONE;
    }
}

static void system_step_first(EcsWorld *world, EcsCommandBuffer *cmd, void *user_data)
{
    (void)world;
    (void)cmd;
    log_step((SchedulerOrderLog *)user_data, TEST_ORDER_FIRST);
}

static void system_step_second(EcsWorld *world, EcsCommandBuffer *cmd, void *user_data)
{
    (void)world;
    (void)cmd;
    log_step((SchedulerOrderLog *)user_data, TEST_ORDER_SECOND);
}

static void system_step_third(EcsWorld *world, EcsCommandBuffer *cmd, void *user_data)
{
    (void)world;
    (void)cmd;
    log_step((SchedulerOrderLog *)user_data, TEST_ORDER_THIRD);
}

static void test_phase_ordering(TestCaseContext *ctx)
{
    EcsScheduler sched;
    EngineResult res = ecs_scheduler_init(&sched, ctx->allocator, TEST_SCHEDULER_CMD_CAP);
    TEST_CHECK_OK(ctx, res);

    EcsWorld world;
    res = ecs_world_init(&world, ctx->allocator, TEST_SCHEDULER_WORLD_CAP);
    TEST_CHECK_OK(ctx, res);

    SchedulerOrderLog log = {0};

    EcsSystemDesc desc3 = {"System3", system_step_third, &log, ECS_PHASE_VARIABLE_GAMEPLAY, TEST_ORDER_THIRD};
    EcsSystemDesc desc1 = {"System1", system_step_first, &log, ECS_PHASE_VARIABLE_GAMEPLAY, TEST_ORDER_FIRST};
    EcsSystemDesc desc2 = {"System2", system_step_second, &log, ECS_PHASE_VARIABLE_GAMEPLAY, TEST_ORDER_SECOND};

    TEST_CHECK_OK(ctx, ecs_scheduler_register_system(&sched, &desc3));
    TEST_CHECK_OK(ctx, ecs_scheduler_register_system(&sched, &desc1));
    TEST_CHECK_OK(ctx, ecs_scheduler_register_system(&sched, &desc2));

    TEST_CHECK_SIZE_EQ(ctx, ecs_scheduler_system_count(&sched), TEST_SCHED_COUNT_THREE);

    res = ecs_scheduler_run_phase(&sched, &world, ECS_PHASE_VARIABLE_GAMEPLAY);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_SIZE_EQ(ctx, log.count, TEST_SCHED_COUNT_THREE);
    TEST_CHECK_U32_EQ(ctx, log.step_ids[TEST_SCHED_INDEX_ZERO], TEST_ORDER_FIRST);
    TEST_CHECK_U32_EQ(ctx, log.step_ids[TEST_SCHED_INDEX_ONE], TEST_ORDER_SECOND);
    TEST_CHECK_U32_EQ(ctx, log.step_ids[TEST_SCHED_INDEX_TWO], TEST_ORDER_THIRD);

    ecs_world_cleanup(&world);
    ecs_scheduler_cleanup(&sched);
}

static void spawn_system(EcsWorld *world, EcsCommandBuffer *cmd, void *user_data)
{
    (void)world;
    EntityId *out = (EntityId *)user_data;
    engine_result_ignore(ecs_command_buffer_spawn(cmd, out));
}

static void test_phase_barrier_flush(TestCaseContext *ctx)
{
    EcsScheduler sched;
    EngineResult res = ecs_scheduler_init(&sched, ctx->allocator, TEST_SCHEDULER_CMD_CAP);
    TEST_CHECK_OK(ctx, res);

    EcsWorld world;
    res = ecs_world_init(&world, ctx->allocator, TEST_SCHEDULER_WORLD_CAP);
    TEST_CHECK_OK(ctx, res);

    EntityId spawned_entity = {0};
    EcsSystemDesc spawner = {"Spawner", spawn_system, &spawned_entity, ECS_PHASE_VARIABLE_GAMEPLAY, TEST_ORDER_FIRST};
    TEST_CHECK_OK(ctx, ecs_scheduler_register_system(&sched, &spawner));

    TEST_CHECK_SIZE_EQ(ctx, ecs_world_entity_count(&world), TEST_SCHED_COUNT_ZERO);

    res = ecs_scheduler_run_phase(&sched, &world, ECS_PHASE_VARIABLE_GAMEPLAY);
    TEST_CHECK_OK(ctx, res);

    TEST_CHECK_SIZE_EQ(ctx, ecs_world_entity_count(&world), TEST_SCHED_COUNT_ONE);
    TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&world, spawned_entity));

    ecs_world_cleanup(&world);
    ecs_scheduler_cleanup(&sched);
}

static const TestCaseDesc k_scheduler_cases[] = {
    {TEST_CASE_SCHEDULER_ORDER, test_phase_ordering},
    {TEST_CASE_SCHEDULER_CMD_BARRIER, test_phase_barrier_flush}};

void test_ecs_scheduler_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ECS_SCHEDULER_SUITE_NAME;
    suite.cases = k_scheduler_cases;
    suite.case_count = sizeof(k_scheduler_cases) / sizeof(k_scheduler_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
