#include "game/test_fps_game_module_bootstrap.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module_bootstrap.h"
#include "game/test_fps_game_lifecycle_defs.h"

static void test_bootstrap(TestCaseContext *context)
{
    FpsGameModule *module = NULL;
    TEST_CHECK_RESULT(context, fps_game_module_bootstrap(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_module_create(context->allocator, NULL, NULL, &module));
    GameModuleDesc desc = {0};
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_RESULT(context, desc.vtable.init(module), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_TRUE(context, fps_game_module_get_game(module) == NULL);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, NULL, NULL, &module));
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_OK(context, desc.vtable.init(module));
    TEST_CHECK_RESULT(context, fps_game_module_set_weapon_settings(module, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
}

void test_fps_game_module_bootstrap_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_BOOTSTRAP_CASE, test_bootstrap}};
    TestSuiteDesc suite = {TEST_FPS_BOOTSTRAP_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
