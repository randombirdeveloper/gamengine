#include "core/test_game_module.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "core/game_module.h"
#include "core/test_game_module_defs.h"

typedef struct DummyGameState {
    uint32_t init_calls;
    uint32_t update_calls;
    uint32_t render_calls;
    uint32_t shutdown_calls;
    float accumulated_time;
} DummyGameState;

static EngineResult dummy_init(void *user_data)
{
    DummyGameState *st = (DummyGameState *)user_data;
    if (st != NULL) {
        st->init_calls += 1U;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult dummy_update(void *user_data, float delta_time)
{
    DummyGameState *st = (DummyGameState *)user_data;
    if (st != NULL) {
        st->update_calls += 1U;
        st->accumulated_time += delta_time;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult dummy_render(void *user_data)
{
    DummyGameState *st = (DummyGameState *)user_data;
    if (st != NULL) {
        st->render_calls += 1U;
    }
    return ENGINE_RESULT_OK;
}

static void dummy_shutdown(void *user_data)
{
    DummyGameState *st = (DummyGameState *)user_data;
    if (st != NULL) {
        st->shutdown_calls += 1U;
    }
}

static void test_module_lifecycle(TestCaseContext *ctx)
{
    GameModuleRegistry reg;
    TEST_CHECK_OK(ctx, game_module_registry_init(&reg));
    TEST_CHECK_U32_EQ(ctx, reg.count, GAME_MODULE_ZERO_U32);
    TEST_CHECK_NULL(ctx, game_module_get_active(&reg));

    DummyGameState state = {0};
    GameModuleDesc desc = {0};
    desc.module_name = TEST_GAME_MODULE_NAME_ALPHA;
    desc.version_major = GAME_MODULE_VERSION_MAJOR;
    desc.version_minor = GAME_MODULE_VERSION_MINOR;
    desc.user_data = &state;
    desc.vtable.init = dummy_init;
    desc.vtable.update = dummy_update;
    desc.vtable.render = dummy_render;
    desc.vtable.shutdown = dummy_shutdown;

    TEST_CHECK_OK(ctx, game_module_register(&reg, &desc));
    TEST_CHECK_U32_EQ(ctx, reg.count, GAME_MODULE_ONE_U32);
    TEST_CHECK_NOT_NULL(ctx, game_module_get_active(&reg));

    TEST_CHECK_OK(ctx, game_module_init_active(&reg));
    TEST_CHECK_U32_EQ(ctx, state.init_calls, 1U);
    TEST_CHECK_TRUE(ctx, reg.is_active_initialized);

    TEST_CHECK_OK(ctx, game_module_update_active(&reg, TEST_GAME_MODULE_DT));
    TEST_CHECK_U32_EQ(ctx, state.update_calls, 1U);

    TEST_CHECK_OK(ctx, game_module_render_active(&reg));
    TEST_CHECK_U32_EQ(ctx, state.render_calls, 1U);

    game_module_shutdown_active(&reg);
    TEST_CHECK_U32_EQ(ctx, state.shutdown_calls, 1U);
    TEST_CHECK_FALSE(ctx, reg.is_active_initialized);
}

static void test_module_multiple_switch(TestCaseContext *ctx)
{
    GameModuleRegistry reg;
    TEST_CHECK_OK(ctx, game_module_registry_init(&reg));

    DummyGameState s1 = {0};
    DummyGameState s2 = {0};

    GameModuleDesc d1 = {0};
    d1.module_name = TEST_GAME_MODULE_NAME_ALPHA;
    d1.user_data = &s1;
    d1.vtable.init = dummy_init;
    d1.vtable.shutdown = dummy_shutdown;

    GameModuleDesc d2 = {0};
    d2.module_name = TEST_GAME_MODULE_NAME_BETA;
    d2.user_data = &s2;
    d2.vtable.init = dummy_init;
    d2.vtable.shutdown = dummy_shutdown;

    TEST_CHECK_OK(ctx, game_module_register(&reg, &d1));
    TEST_CHECK_OK(ctx, game_module_register(&reg, &d2));
    TEST_CHECK_U32_EQ(ctx, reg.count, 2U);

    TEST_CHECK_OK(ctx, game_module_init_active(&reg));
    TEST_CHECK_U32_EQ(ctx, s1.init_calls, 1U);

    TEST_CHECK_OK(ctx, game_module_set_active(&reg, TEST_GAME_MODULE_NAME_BETA));
    TEST_CHECK_U32_EQ(ctx, s1.shutdown_calls, 1U);

    const GameModuleDesc *active = game_module_get_active(&reg);
    TEST_CHECK_NOT_NULL(ctx, active);
    TEST_CHECK_CSTR_EQ(ctx, active->module_name, TEST_GAME_MODULE_NAME_BETA);

    TEST_CHECK_OK(ctx, game_module_init_active(&reg));
    TEST_CHECK_U32_EQ(ctx, s2.init_calls, 1U);
}

static void test_module_invalid_args(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, game_module_registry_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, game_module_register(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, game_module_set_active(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, game_module_get_active(NULL));
    TEST_CHECK_RESULT(ctx, game_module_init_active(NULL), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, game_module_update_active(NULL, TEST_GAME_MODULE_DT), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, game_module_render_active(NULL), ENGINE_RESULT_ERR_NOT_FOUND);

    GameModuleRegistry reg;
    TEST_CHECK_OK(ctx, game_module_registry_init(&reg));
    TEST_CHECK_RESULT(ctx, game_module_set_active(&reg, TEST_GAME_MODULE_NAME_ALPHA), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, game_module_update_active(&reg, TEST_GAME_MODULE_DT), ENGINE_RESULT_ERR_NOT_FOUND);
}

static const TestCaseDesc k_game_module_cases[] = {
    {TEST_CASE_GAME_MODULE_LIFECYCLE, test_module_lifecycle},
    {TEST_CASE_GAME_MODULE_MULTIPLE, test_module_multiple_switch},
    {TEST_CASE_GAME_MODULE_INVALID, test_module_invalid_args}};

void test_game_module_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_GAME_MODULE_SUITE_NAME;
    suite.cases = k_game_module_cases;
    suite.case_count = sizeof(k_game_module_cases) / sizeof(k_game_module_cases[0]);
    test_runner_register_suite(runner, &suite);
}
