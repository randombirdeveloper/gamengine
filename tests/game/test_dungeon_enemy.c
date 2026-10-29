#include "game/test_dungeon_enemy.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_enemy.h"
#include "game/test_dungeon_enemy_defs.h"

static void test_dungeon_enemy_spawn_and_damage(TestCaseContext *ctx)
{
    DungeonEnemyPool pool = {0};
    TEST_CHECK_OK(ctx, dungeon_enemy_pool_init(&pool));
    TEST_CHECK_U32_EQ(ctx, pool.enemy_count, DUNGEON_U32_ZERO);
    TEST_CHECK_FALSE(ctx, pool.boss_alive);

    Vec3 pos = vec3_create(TEST_ENEMY_POS_X, TEST_ENEMY_POS_Y, DUNGEON_F32_ZERO);
    uint32_t skeleton_idx = DUNGEON_U32_ZERO;
    TEST_CHECK_OK(ctx, dungeon_enemy_spawn(&pool, pos, DUNGEON_ENEMY_TYPE_SKELETON, &skeleton_idx));
    TEST_CHECK_U32_EQ(ctx, pool.enemy_count, DUNGEON_U32_ONE);
    TEST_CHECK_U32_EQ(ctx, dungeon_enemy_get_alive_count(&pool), DUNGEON_U32_ONE);

    uint32_t boss_idx = DUNGEON_U32_ZERO;
    TEST_CHECK_OK(ctx, dungeon_enemy_spawn(&pool, pos, DUNGEON_ENEMY_TYPE_BOSS, &boss_idx));
    TEST_CHECK_TRUE(ctx, pool.boss_alive);
    TEST_CHECK_U32_EQ(ctx, pool.boss_index, boss_idx);

    uint32_t gold_drop = DUNGEON_U32_ZERO;
    uint32_t rune_drop = DUNGEON_ITEM_TYPE_NONE;
    TEST_CHECK_OK(ctx, dungeon_enemy_take_damage(&pool, skeleton_idx, DUNGEON_ENEMY_HP_SKELETON, &gold_drop, &rune_drop));
    TEST_CHECK_U32_EQ(ctx, gold_drop, DUNGEON_DROP_GOLD_SKELETON);
    TEST_CHECK_U32_EQ(ctx, rune_drop, DUNGEON_ITEM_TYPE_POTION_HEALTH);
    TEST_CHECK_FALSE(ctx, pool.enemies[skeleton_idx].is_alive);

    gold_drop = DUNGEON_U32_ZERO;
    rune_drop = DUNGEON_ITEM_TYPE_NONE;
    TEST_CHECK_OK(ctx, dungeon_enemy_take_damage(&pool, boss_idx, DUNGEON_ENEMY_HP_BOSS, &gold_drop, &rune_drop));
    TEST_CHECK_U32_EQ(ctx, gold_drop, DUNGEON_DROP_GOLD_BOSS);
    TEST_CHECK_U32_EQ(ctx, rune_drop, DUNGEON_ITEM_TYPE_RUNE_VOID);
    TEST_CHECK_FALSE(ctx, pool.boss_alive);
}

static void test_dungeon_enemy_ai_update(TestCaseContext *ctx)
{
    DungeonEnemyPool pool = {0};
    DungeonMatrix matrix = {0};
    TEST_CHECK_OK(ctx, dungeon_enemy_pool_init(&pool));
    TEST_CHECK_OK(ctx, dungeon_matrix_init(&matrix, DUNGEON_TILE_FLOOR));

    Vec3 pos = vec3_create(TEST_ENEMY_POS_X, TEST_ENEMY_POS_Y, DUNGEON_F32_ZERO);
    uint32_t enemy_idx = DUNGEON_U32_ZERO;
    TEST_CHECK_OK(ctx, dungeon_enemy_spawn(&pool, pos, DUNGEON_ENEMY_TYPE_ORC, &enemy_idx));

    Vec3 far_player = vec3_create(TEST_PLAYER_FAR_X, TEST_PLAYER_FAR_Y, DUNGEON_F32_ZERO);
    float damage = DUNGEON_F32_ZERO;
    TEST_CHECK_OK(ctx, dungeon_enemy_update_ai(&pool, &matrix, far_player, TEST_ENEMY_DELTA_TIME, &damage));
    TEST_CHECK_FALSE(ctx, pool.enemies[enemy_idx].is_aggro);
    TEST_CHECK_TRUE(ctx, damage == DUNGEON_F32_ZERO);

    Vec3 near_player = vec3_create(TEST_PLAYER_NEAR_X, TEST_PLAYER_NEAR_Y, DUNGEON_F32_ZERO);
    damage = DUNGEON_F32_ZERO;
    TEST_CHECK_OK(ctx, dungeon_enemy_update_ai(&pool, &matrix, near_player, TEST_ENEMY_DELTA_TIME, &damage));
    TEST_CHECK_TRUE(ctx, pool.enemies[enemy_idx].is_aggro);
    TEST_CHECK_TRUE(ctx, damage > DUNGEON_F32_ZERO);
}

static void test_dungeon_enemy_invalid_args(TestCaseContext *ctx)
{
    DungeonEnemyPool pool = {0};
    DungeonMatrix matrix = {0};
    Vec3 pos = vec3_create(DUNGEON_F32_ZERO, DUNGEON_F32_ZERO, DUNGEON_F32_ZERO);
    uint32_t out_idx = DUNGEON_U32_ZERO;
    float dmg = DUNGEON_F32_ZERO;
    uint32_t gold = DUNGEON_U32_ZERO;
    uint32_t rune = DUNGEON_ITEM_TYPE_NONE;

    TEST_CHECK_RESULT(ctx, dungeon_enemy_pool_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_enemy_spawn(NULL, pos, DUNGEON_ENEMY_TYPE_SKELETON, &out_idx), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_enemy_spawn(&pool, pos, DUNGEON_ENEMY_TYPE_SKELETON, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_enemy_populate_from_gen(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_enemy_update_ai(NULL, &matrix, pos, TEST_ENEMY_DELTA_TIME, &dmg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_enemy_take_damage(NULL, DUNGEON_U32_ZERO, DUNGEON_F32_ONE, &gold, &rune), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_enemy_take_damage(&pool, TEST_ENEMY_OUT_OF_BOUNDS_IDX, DUNGEON_F32_ONE, &gold, &rune), ENGINE_RESULT_ERR_NOT_FOUND);

    TEST_CHECK_U32_EQ(ctx, dungeon_enemy_get_alive_count(NULL), DUNGEON_U32_ZERO);
}

static const TestCaseDesc k_dungeon_enemy_cases[] = {
    {TEST_CASE_DUNGEON_ENEMY_SPAWN_DAMAGE, test_dungeon_enemy_spawn_and_damage},
    {TEST_CASE_DUNGEON_ENEMY_AI, test_dungeon_enemy_ai_update},
    {TEST_CASE_DUNGEON_ENEMY_INVALID_ARGS, test_dungeon_enemy_invalid_args}};

void test_dungeon_enemy_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_ENEMY_SUITE_NAME;
    suite.cases = k_dungeon_enemy_cases;
    suite.case_count = sizeof(k_dungeon_enemy_cases) / sizeof(k_dungeon_enemy_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
