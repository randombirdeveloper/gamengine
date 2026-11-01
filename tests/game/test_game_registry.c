#include "game/test_game_registry.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/game_registry.h"
#include "game/test_game_registry_defs.h"

static void test_game_reg_lifecycle_case(TestCaseContext *ctx)
{
    GameModuleRegistry module_reg = {0};
    GameRegistryContext reg_ctx = {0};
    reg_ctx.allocator = ctx->allocator;
    reg_ctx.seed = TEST_GAME_REG_SEED;

    GameRegistry *reg = NULL;
    TEST_CHECK_OK(ctx, game_registry_create(&reg_ctx, &module_reg, &reg));
    TEST_CHECK_NOT_NULL(ctx, reg);

    TEST_CHECK_NOT_NULL(ctx, game_module_get_active(&module_reg));
    TEST_CHECK_OK(ctx, game_module_init_active(&module_reg));

    game_registry_handle_key_down(reg, TEST_GAME_REG_SCANCODE);

    TEST_CHECK_OK(ctx, game_registry_destroy(reg));
}

static void test_game_reg_guards_case(TestCaseContext *ctx)
{
    GameRegistry *reg = NULL;
    GameModuleRegistry module_reg = {0};
    TEST_CHECK_RESULT(ctx, game_registry_create(NULL, &module_reg, &reg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, game_registry_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, game_registry_load_scene(NULL, string_view_empty(), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    game_registry_handle_key_down(NULL, U32_ZERO);
}

static const TestCaseDesc k_cases[] = {
    {TEST_CASE_GAME_REG_LIFECYCLE, test_game_reg_lifecycle_case},
    {TEST_CASE_GAME_REG_GUARDS, test_game_reg_guards_case}
};

static const TestSuiteDesc k_suite = {
    TEST_GAME_REG_SUITE_NAME,
    k_cases,
    sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST])
};

void test_game_registry_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_suite);
}
