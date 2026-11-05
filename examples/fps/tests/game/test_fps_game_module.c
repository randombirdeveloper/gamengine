#include "game/test_fps_game_module.h"
#include <string.h>
#include "ecs/ecs_world.h"
#include "game/fps_monster_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_game_module.h"
#include "game/test_fps_game_module_defs.h"
#include "platform/platform_defs.h"

static EngineResult mod_oom_operation(Allocator *allocator, void *user_data)
{
    (void)user_data;
    FpsGameModule *mod = NULL;
    EngineResult status = fixture_fps_module_create(allocator, NULL, NULL, &mod);
    if (status == ENGINE_RESULT_OK) {
        status = fps_game_module_destroy(mod);
    }
    return status;
}

static void test_fps_mod_lifecycle_case(TestCaseContext *ctx)
{
    FpsGameModule *mod = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_module_create(ctx->allocator, NULL, NULL, &mod));
    TEST_CHECK_NOT_NULL(ctx, mod);

    GameModuleDesc desc = {0};
    TEST_CHECK_OK(ctx, fps_game_module_get_desc(mod, &desc));
    TEST_CHECK_NOT_NULL(ctx, desc.module_name);
    TEST_CHECK_TRUE(ctx, desc.vtable.init != NULL);
    TEST_CHECK_TRUE(ctx, desc.vtable.update != NULL);
    TEST_CHECK_TRUE(ctx, desc.vtable.render != NULL);
    TEST_CHECK_TRUE(ctx, desc.vtable.shutdown != NULL);

    TEST_CHECK_OK(ctx, desc.vtable.init(desc.user_data));
    TEST_CHECK_NOT_NULL(ctx, fps_game_module_get_game(mod));
    TEST_CHECK_NOT_NULL(ctx, fps_game_module_get_view(mod));

    TEST_CHECK_OK(ctx, desc.vtable.update(desc.user_data, TEST_FPS_MOD_DELTA));
    TEST_CHECK_OK(ctx, desc.vtable.render(desc.user_data));

    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_ESCAPE);
    TEST_CHECK_TRUE(ctx, fps_game_module_get_game(mod)->is_paused);
    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_ESCAPE);
    TEST_CHECK_TRUE(ctx, !fps_game_module_get_game(mod)->is_paused);
    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_C);
    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_Z);
    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_V);
    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_1);
    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_2);
    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_E);
    fps_game_module_handle_key_down(mod, PLATFORM_SCANCODE_R);
    fps_game_module_handle_key_down(NULL, PLATFORM_SCANCODE_ESCAPE);

    desc.vtable.shutdown(desc.user_data);
    TEST_CHECK_NULL(ctx, fps_game_module_get_game(mod));
    TEST_CHECK_NULL(ctx, fps_game_module_get_view(mod));

    TEST_CHECK_OK(ctx, fps_game_module_destroy(mod));
}

static void test_fps_mod_guards_case(TestCaseContext *ctx)
{
    FpsGameModule *mod = NULL;
    GameModuleDesc desc = {0};
    TEST_CHECK_RESULT(ctx, fixture_fps_module_create(NULL, NULL, NULL, &mod), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fixture_fps_module_create(ctx->allocator, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_module_destroy(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_module_get_desc(NULL, &desc), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_module_get_desc(mod, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_NULL(ctx, fps_game_module_get_game(NULL));
    TEST_CHECK_NULL(ctx, fps_game_module_get_view(NULL));
}

static void test_fps_mod_bind_scene_case(TestCaseContext *ctx)
{
    FpsGameModule *mod = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_module_create(ctx->allocator, NULL, NULL, &mod));
    TEST_CHECK_NOT_NULL(ctx, mod);

    EcsWorld ecs = {0};
    TEST_CHECK_OK(ctx, ecs_world_init(&ecs, ctx->allocator, TEST_FPS_MOD_ECS_CAPACITY));

    TEST_CHECK_RESULT(ctx, fps_game_module_bind_scene_json(NULL, TEST_FPS_MOD_JSON_TARGET, strlen(TEST_FPS_MOD_JSON_TARGET)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_module_bind_scene_json(mod, NULL, strlen(TEST_FPS_MOD_JSON_TARGET)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_module_bind_scene_json(mod, TEST_FPS_MOD_JSON_TARGET, SIZE_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_game_module_bind_scene_json(mod, TEST_FPS_MOD_JSON_TARGET, strlen(TEST_FPS_MOD_JSON_TARGET)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    GameModuleDesc desc = {0};
    TEST_CHECK_OK(ctx, fps_game_module_get_desc(mod, &desc));
    TEST_CHECK_OK(ctx, desc.vtable.init(desc.user_data));
    fps_game_module_set_ecs(mod, &ecs);

    TEST_CHECK_OK(ctx, fps_game_module_bind_scene_json(mod, TEST_FPS_MOD_JSON_TARGET, strlen(TEST_FPS_MOD_JSON_TARGET)));
    FpsGame *game = fps_game_module_get_game(mod);
    TEST_CHECK_NOT_NULL(ctx, game);
    TEST_CHECK_TRUE(ctx, game->monster_count > FPS_U32_ZERO);
    uint32_t target_idx = game->monster_count - FPS_U32_ONE;
    TEST_CHECK_U32_EQ(ctx, game->monsters[target_idx].role, FPS_MONSTER_ROLE_TRAINING);
    TEST_CHECK_U32_EQ(ctx, game->monsters[target_idx].persistent_id, 17U);
    TEST_CHECK_TRUE(ctx, game->has_level_hospital);

    uint32_t prior_count = game->monster_count;
    uint32_t prior_gen = game->next_monster_generation;
    FpsHospital prior_hosp = game->hospital;
    bool prior_has_level = game->has_level_hospital;

    TEST_CHECK_RESULT(ctx, fps_game_module_bind_scene_json(mod, TEST_FPS_MOD_JSON_MALFORMED, strlen(TEST_FPS_MOD_JSON_MALFORMED)), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_U32_EQ(ctx, game->monster_count, prior_count);
    TEST_CHECK_U32_EQ(ctx, game->next_monster_generation, prior_gen);
    TEST_CHECK_TRUE(ctx, game->has_level_hospital == prior_has_level);
    TEST_CHECK_TRUE(ctx, memcmp(&game->hospital, &prior_hosp, sizeof(FpsHospital)) == 0);

    TEST_CHECK_RESULT(ctx, fps_game_module_bind_scene_json(mod, TEST_FPS_MOD_JSON_DUP_PID, strlen(TEST_FPS_MOD_JSON_DUP_PID)), ENGINE_RESULT_ERR_ALREADY_EXISTS);
    TEST_CHECK_U32_EQ(ctx, game->monster_count, prior_count);
    TEST_CHECK_U32_EQ(ctx, game->next_monster_generation, prior_gen);
    TEST_CHECK_TRUE(ctx, game->has_level_hospital == prior_has_level);
    TEST_CHECK_TRUE(ctx, memcmp(&game->hospital, &prior_hosp, sizeof(FpsHospital)) == 0);

    ecs_world_cleanup(&ecs);
    desc.vtable.shutdown(desc.user_data);
    TEST_CHECK_OK(ctx, fps_game_module_destroy(mod));
}

static void test_fps_mod_oom_sweep_case(TestCaseContext *ctx)
{
    fixture_memory_run_oom_sweep(ctx, mod_oom_operation, NULL, TEST_FPS_MOD_OOM_MAX_CALLS);
}

static const TestCaseDesc k_fps_mod_cases[] = {
    {TEST_CASE_FPS_MOD_LIFECYCLE, test_fps_mod_lifecycle_case},
    {TEST_CASE_FPS_MOD_GUARDS, test_fps_mod_guards_case},
    {TEST_CASE_FPS_MOD_BIND_SCENE, test_fps_mod_bind_scene_case},
    {TEST_CASE_FPS_MOD_OOM, test_fps_mod_oom_sweep_case}
};

static const TestSuiteDesc k_fps_mod_suite = {
    TEST_FPS_MOD_SUITE_NAME,
    k_fps_mod_cases,
    sizeof(k_fps_mod_cases) / sizeof(k_fps_mod_cases[INDEX_FIRST])
};

void test_fps_game_module_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_mod_suite);
}
