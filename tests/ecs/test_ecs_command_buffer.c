#include "ecs/test_ecs_command_buffer.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "ecs/ecs_command_buffer.h"
#include "ecs/ecs_world.h"
#include "ecs/test_ecs_command_buffer_defs.h"

static void test_record_and_flush(TestCaseContext *ctx)
{
    EcsWorld world;
    EngineResult res = ecs_world_init(&world, ctx->allocator, TEST_CMD_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    ComponentDescriptor desc = {"Payload", sizeof(CmdTestPayload), _Alignof(CmdTestPayload)};
    ComponentTypeId type_id = 0;
    res = ecs_world_register_component(&world, &desc, &type_id);
    TEST_CHECK_OK(ctx, res);

    EcsCommandBuffer cmd;
    res = ecs_command_buffer_init(&cmd, ctx->allocator, TEST_CMD_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    EntityId e1 = {0};
    res = ecs_world_spawn(&world, &e1);
    TEST_CHECK_OK(ctx, res);

    CmdTestPayload payload = {TEST_CMD_PAYLOAD_X, TEST_CMD_PAYLOAD_Y};
    res = ecs_command_buffer_attach(&cmd, e1, type_id, &payload, sizeof(CmdTestPayload));
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, ecs_command_buffer_count(&cmd), TEST_CMD_COUNT_ONE);

    TEST_CHECK_TRUE(ctx, !ecs_world_has(&world, e1, type_id));

    res = ecs_command_buffer_flush(&cmd, &world);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, ecs_command_buffer_count(&cmd), TEST_CMD_COUNT_ZERO);

    TEST_CHECK_TRUE(ctx, ecs_world_has(&world, e1, type_id));

    res = ecs_command_buffer_despawn(&cmd, e1);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&world, e1));

    res = ecs_command_buffer_flush(&cmd, &world);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, !ecs_world_is_alive(&world, e1));

    ecs_command_buffer_cleanup(&cmd);
    ecs_world_cleanup(&world);
}

static void test_growth_and_clear(TestCaseContext *ctx)
{
    EcsCommandBuffer cmd;
    EngineResult res = ecs_command_buffer_init(&cmd, ctx->allocator, TEST_CMD_INITIAL_CAP);
    TEST_CHECK_OK(ctx, res);

    for (size_t i = INDEX_FIRST; i < TEST_CMD_GROWTH_COUNT; i += INDEX_STEP) {
        EntityId e = {(uint32_t)i, 1};
        CmdTestPayload p = {(float)i, (float)i};
        res = ecs_command_buffer_attach(&cmd, e, 0, &p, sizeof(CmdTestPayload));
        TEST_CHECK_OK(ctx, res);
    }

    TEST_CHECK_SIZE_EQ(ctx, ecs_command_buffer_count(&cmd), TEST_CMD_GROWTH_COUNT);

    ecs_command_buffer_clear(&cmd);
    TEST_CHECK_SIZE_EQ(ctx, ecs_command_buffer_count(&cmd), TEST_CMD_COUNT_ZERO);

    ecs_command_buffer_cleanup(&cmd);
}

static const TestCaseDesc k_cmd_cases[] = {
    {TEST_CASE_CMD_BUFFER_RECORD_FLUSH, test_record_and_flush},
    {TEST_CASE_CMD_BUFFER_GROWTH, test_growth_and_clear}};

void test_ecs_command_buffer_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_ECS_CMD_BUFFER_SUITE_NAME;
    suite.cases = k_cmd_cases;
    suite.case_count = sizeof(k_cmd_cases) / sizeof(k_cmd_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
