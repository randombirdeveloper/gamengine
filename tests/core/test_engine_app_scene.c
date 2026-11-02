#include "core/test_engine_app_scene.h"
#include "core/engine_app_scene.h"
#include "core/engine_app_state_types.h"
#include "core/test_engine_app_defs.h"
#include "core/test_engine_app_scene_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module_defs.h"

static void test_fps_scene_selection(TestCaseContext *context)
{
    TEST_CHECK_RESULT(context, engine_app_load_startup_scene(NULL, ENGINE_APP_ARGC_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    char *arguments[] = {TEST_ENGINE_APP_PROG_NAME, TEST_ENGINE_APP_FLAG_HEADLESS,
        ENGINE_APP_FLAG_SCENE, TEST_APP_SCENE_URI};
    EngineApp *app = NULL;
    TEST_CHECK_OK(context, engine_app_create(context->allocator, TEST_APP_SCENE_ARGUMENT_COUNT, arguments, &app));
    if (app == NULL) {
        return;
    }
    const GameModuleDesc *module = game_module_get_active(engine_app_get_game_modules(app));
    TEST_CHECK_NOT_NULL(context, module);
    if (module != NULL) {
        TEST_CHECK_TRUE(context, strcmp(module->module_name, FPS_MODULE_NAME) == I32_ZERO);
        TEST_CHECK_TRUE(context, app->game_modules.is_active_initialized);
    }
    TEST_CHECK_OK(context, engine_app_destroy(app));
}

void test_engine_app_scene_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_APP_SCENE_CASE, test_fps_scene_selection}};
    TestSuiteDesc suite = {TEST_APP_SCENE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
