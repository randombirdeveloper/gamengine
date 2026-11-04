#include "game/test_fps_game_module_presentation.h"
#include <math.h>
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module_presentation.h"
#include "game/fps_game_module_types.h"
#include "game/test_fps_game_module_presentation_defs.h"
static void test_terminal(TestCaseContext *context)
{
    TEST_CHECK_RESULT(context, fps_game_module_update_terminal(NULL, FPS_F32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_game_module_dispatch_feedback(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsGameModule *module = NULL;
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, NULL, NULL, &module));
    TEST_CHECK_RESULT(context, fps_game_module_dispatch_feedback(module), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    GameModuleDesc desc = {0};
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_OK(context, desc.vtable.init(module));
    TEST_CHECK_RESULT(context, fps_game_module_update_terminal(module, FPS_F32_ONE), ENGINE_RESULT_ERR_CORRUPT_STATE);
    FpsMonster *monster = &module->game->monsters[U32_ZERO];
    uint32_t audio = U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_apply_damage(monster, monster->health, &audio));
    module->game->is_victory = true;
    TEST_CHECK_OK(context, fps_game_module_update_terminal(module, FPS_F32_HALF));
    TEST_CHECK_TRUE(context, module->current_snapshot.monsters[U32_ZERO].animation.anim_time > FPS_F32_ZERO);
    TEST_CHECK_OK(context, fps_game_module_dispatch_feedback(module));
    TEST_CHECK_RESULT(context, fps_game_module_update_terminal(module, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
}
void test_fps_game_module_presentation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_MODULE_PRESENTATION_CASE, test_terminal}};
    TestSuiteDesc suite = {TEST_MODULE_PRESENTATION_SUITE, cases, sizeof(cases) / sizeof(cases[U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
