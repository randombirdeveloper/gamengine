#include "game/test_dungeon_game_module.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_game.h"
#include "game/dungeon_game_module.h"
#include "game/dungeon_renderer.h"
#include "game/test_dungeon_game_module_defs.h"

static void test_dungeon_mod_lifecycle_case(TestCaseContext *ctx)
{
    DungeonGameModule *mod = NULL;
    TEST_CHECK_OK(ctx, dungeon_game_module_create(ctx->allocator, NULL, NULL, TEST_DUNGEON_MOD_SEED, &mod));
    TEST_CHECK_NOT_NULL(ctx, mod);

    GameModuleDesc desc = {0};
    TEST_CHECK_OK(ctx, dungeon_game_module_get_desc(mod, &desc));
    TEST_CHECK_NOT_NULL(ctx, desc.module_name);
    TEST_CHECK_TRUE(ctx, desc.vtable.init != NULL);
    TEST_CHECK_TRUE(ctx, desc.vtable.update != NULL);
    TEST_CHECK_TRUE(ctx, desc.vtable.render != NULL);
    TEST_CHECK_TRUE(ctx, desc.vtable.shutdown != NULL);

    TEST_CHECK_OK(ctx, desc.vtable.init(desc.user_data));
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_module_get_game(mod));
    TEST_CHECK_NOT_NULL(ctx, dungeon_game_module_get_view(mod));
    TEST_CHECK_TRUE(ctx, dungeon_game_module_get_game(mod)->walls.count > U32_ZERO);

    TEST_CHECK_OK(ctx, desc.vtable.update(desc.user_data, TEST_DUNGEON_MOD_DT));
    TEST_CHECK_OK(ctx, desc.vtable.render(desc.user_data));
    TEST_CHECK_TRUE(ctx, dungeon_renderer_get_primitive_count(dungeon_game_module_get_renderer(mod)) > U32_ZERO);

    dungeon_game_module_handle_key_down(mod, TEST_DUNGEON_MOD_SCANCODE);

    desc.vtable.shutdown(desc.user_data);
    TEST_CHECK_NULL(ctx, dungeon_game_module_get_game(mod));
    TEST_CHECK_NULL(ctx, dungeon_game_module_get_view(mod));

    TEST_CHECK_OK(ctx, dungeon_game_module_destroy(mod));
}

static void test_dungeon_mod_guards_case(TestCaseContext *ctx)
{
    DungeonGameModule *mod = NULL;
    TEST_CHECK_RESULT(ctx, dungeon_game_module_create(NULL, NULL, NULL, TEST_DUNGEON_MOD_SEED, &mod), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_module_create(ctx->allocator, NULL, NULL, TEST_DUNGEON_MOD_SEED, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_module_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_game_module_get_desc(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, dungeon_game_module_get_game(NULL));
    TEST_CHECK_NULL(ctx, dungeon_game_module_get_view(NULL));
    dungeon_game_module_handle_key_down(NULL, U32_ZERO);
}

static const TestCaseDesc k_cases[] = {
    {TEST_CASE_DUNGEON_MOD_LIFECYCLE, test_dungeon_mod_lifecycle_case},
    {TEST_CASE_DUNGEON_MOD_GUARDS, test_dungeon_mod_guards_case}
};

static const TestSuiteDesc k_suite = {
    TEST_DUNGEON_MOD_SUITE_NAME,
    k_cases,
    sizeof(k_cases) / sizeof(k_cases[INDEX_FIRST])
};

void test_dungeon_game_module_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_suite);
}
