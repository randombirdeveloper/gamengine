#include "physics/common/test_collision_layers.h"
#include <string.h>
#include "config/config_store.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "physics/common/collision_layers.h"
#include "physics/common/test_collision_layers_defs.h"

static void test_collision_matrix_registration_and_symmetry(TestCaseContext *ctx)
{
    CollisionMatrix matrix = {0};
    TEST_CHECK_OK(ctx, collision_matrix_init(&matrix));

    StringView player_sv = string_view_from_parts(TEST_CL_LAYER_PLAYER, strlen(TEST_CL_LAYER_PLAYER));
    StringView enemy_sv = string_view_from_parts(TEST_CL_LAYER_ENEMY, strlen(TEST_CL_LAYER_ENEMY));
    StringView proj_sv = string_view_from_parts(TEST_CL_LAYER_PROJECTILE, strlen(TEST_CL_LAYER_PROJECTILE));

    uint32_t player_idx = 0U;
    uint32_t enemy_idx = 0U;
    uint32_t proj_idx = 0U;

    TEST_CHECK_OK(ctx, collision_matrix_register_layer(&matrix, player_sv, &player_idx));
    TEST_CHECK_OK(ctx, collision_matrix_register_layer(&matrix, enemy_sv, &enemy_idx));
    TEST_CHECK_OK(ctx, collision_matrix_register_layer(&matrix, proj_sv, &proj_idx));

    TEST_CHECK_U32_EQ(ctx, matrix.layer_count, 3U);
    TEST_CHECK_TRUE(ctx, collision_matrix_can_collide(&matrix, player_idx, enemy_idx));
    TEST_CHECK_TRUE(ctx, collision_matrix_can_collide(&matrix, enemy_idx, player_idx));
    TEST_CHECK_TRUE(ctx, collision_matrix_can_collide(&matrix, player_idx, proj_idx));

    TEST_CHECK_OK(ctx, collision_matrix_set_collision(&matrix, player_idx, proj_idx, false));
    TEST_CHECK_FALSE(ctx, collision_matrix_can_collide(&matrix, player_idx, proj_idx));
    TEST_CHECK_FALSE(ctx, collision_matrix_can_collide(&matrix, proj_idx, player_idx));
    TEST_CHECK_TRUE(ctx, collision_matrix_can_collide(&matrix, enemy_idx, proj_idx));

    TEST_CHECK_OK(ctx, collision_matrix_set_collision(&matrix, player_idx, proj_idx, true));
    TEST_CHECK_TRUE(ctx, collision_matrix_can_collide(&matrix, player_idx, proj_idx));

    uint32_t found_idx = 0U;
    TEST_CHECK_OK(ctx, collision_matrix_find_layer(&matrix, enemy_sv, &found_idx));
    TEST_CHECK_U32_EQ(ctx, found_idx, enemy_idx);

    StringView missing_sv = string_view_from_parts("missing", 7U);
    TEST_CHECK_RESULT(ctx, collision_matrix_find_layer(&matrix, missing_sv, &found_idx), ENGINE_RESULT_ERR_NOT_FOUND);
}

static void test_collision_matrix_config_loading(TestCaseContext *ctx)
{
    CollisionMatrix matrix = {0};
    TEST_CHECK_OK(ctx, collision_matrix_init(&matrix));

    ConfigStore *store = NULL;
    TEST_CHECK_OK(ctx, config_store_create(ctx->allocator, &store));

    const char cfg_key[] = "physics.layers.layer_names";
    StringView key_sv = string_view_from_parts(cfg_key, strlen(cfg_key));
    ConfigValue elements[3];
    memset(elements, 0, sizeof(elements));
    elements[0].type = CONFIG_VALUE_TYPE_STRING;
    elements[0].string_val = string_view_from_parts(TEST_CL_LAYER_PLAYER, strlen(TEST_CL_LAYER_PLAYER));
    elements[1].type = CONFIG_VALUE_TYPE_STRING;
    elements[1].string_val = string_view_from_parts(TEST_CL_LAYER_ENEMY, strlen(TEST_CL_LAYER_ENEMY));
    elements[2].type = CONFIG_VALUE_TYPE_STRING;
    elements[2].string_val = string_view_from_parts(TEST_CL_LAYER_PROJECTILE, strlen(TEST_CL_LAYER_PROJECTILE));

    ConfigValue arr_val = {0};
    TEST_CHECK_OK(ctx, config_store_make_array(store, CONFIG_VALUE_TYPE_STRING, elements, 3U, &arr_val));
    TEST_CHECK_OK(ctx, config_store_set(store, key_sv, arr_val));

    TEST_CHECK_OK(ctx, collision_matrix_load_from_config(&matrix, store));
    TEST_CHECK_U32_EQ(ctx, matrix.layer_count, 3U);

    uint32_t dummy = 0U;
    StringView p_sv = string_view_from_parts(TEST_CL_LAYER_PLAYER, strlen(TEST_CL_LAYER_PLAYER));
    TEST_CHECK_OK(ctx, collision_matrix_find_layer(&matrix, p_sv, &dummy));

    TEST_CHECK_OK(ctx, config_store_destroy(store));
}

static const TestCaseDesc COLLISION_LAYERS_CASES[] = {
    { TEST_CL_CASE_MATRIX, test_collision_matrix_registration_and_symmetry },
    { TEST_CL_CASE_CONFIG, test_collision_matrix_config_loading }
};

void test_collision_layers_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_COLLISION_LAYERS_SUITE,
        .cases = COLLISION_LAYERS_CASES,
        .case_count = sizeof(COLLISION_LAYERS_CASES) / sizeof(COLLISION_LAYERS_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
