#include "game/test_dungeon_gen.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_gen.h"
#include "game/test_dungeon_gen_defs.h"

static void test_dungeon_gen_nominal(TestCaseContext *ctx)
{
    DungeonMatrix matrix = {0};
    DungeonGenConfig cfg = dungeon_gen_config_default();
    DungeonGenResult res = {0};

    TEST_CHECK_OK(ctx, dungeon_gen_execute(&matrix, &cfg, &res));
    TEST_CHECK_TRUE(ctx, res.room_count >= DUNGEON_ROOM_MIN_COUNT);
    TEST_CHECK_TRUE(ctx, res.room_count <= DUNGEON_GEN_MAX_ROOMS);

    uint32_t spawn_tile = DUNGEON_TILE_EMPTY;
    TEST_CHECK_OK(ctx, dungeon_matrix_get(&matrix, res.spawn_tile_x, res.spawn_tile_y, &spawn_tile));
    TEST_CHECK_U32_EQ(ctx, spawn_tile, DUNGEON_TILE_SPAWN);

    uint32_t boss_tile = DUNGEON_TILE_EMPTY;
    TEST_CHECK_OK(ctx, dungeon_matrix_get(&matrix, res.boss_tile_x, res.boss_tile_y, &boss_tile));
    TEST_CHECK_U32_EQ(ctx, boss_tile, DUNGEON_TILE_BOSS_ROOM);
    const DungeonRoom *boss_room = &res.rooms[res.room_count - DUNGEON_U32_ONE];
    uint32_t exit_col = (boss_room->center_x + DUNGEON_U32_ONE < boss_room->x + boss_room->width) ? (boss_room->center_x + DUNGEON_U32_ONE) : boss_room->x;
    uint32_t exit_tile = DUNGEON_TILE_EMPTY;
    TEST_CHECK_OK(ctx, dungeon_matrix_get(&matrix, exit_col, boss_room->center_y, &exit_tile));
    TEST_CHECK_U32_EQ(ctx, exit_tile, DUNGEON_TILE_EXIT);

    TEST_CHECK_TRUE(ctx, res.spawn_tile_x != res.boss_tile_x || res.spawn_tile_y != res.boss_tile_y);
}

static void test_dungeon_gen_different_seeds(TestCaseContext *ctx)
{
    DungeonMatrix matrix_a = {0};
    DungeonMatrix matrix_b = {0};
    DungeonGenConfig cfg_a = dungeon_gen_config_default();
    cfg_a.seed = TEST_GEN_SEED_A;
    cfg_a.sequence = TEST_GEN_SEQ;

    DungeonGenConfig cfg_b = dungeon_gen_config_default();
    cfg_b.seed = TEST_GEN_SEED_B;
    cfg_b.sequence = TEST_GEN_SEQ;

    DungeonGenResult res_a = {0};
    DungeonGenResult res_b = {0};

    TEST_CHECK_OK(ctx, dungeon_gen_execute(&matrix_a, &cfg_a, &res_a));
    TEST_CHECK_OK(ctx, dungeon_gen_execute(&matrix_b, &cfg_b, &res_b));

    bool different = (res_a.spawn_tile_x != res_b.spawn_tile_x) ||
                     (res_a.spawn_tile_y != res_b.spawn_tile_y) ||
                     (res_a.boss_tile_x != res_b.boss_tile_x) ||
                     (res_a.boss_tile_y != res_b.boss_tile_y);
    TEST_CHECK_TRUE(ctx, different);
}

static void test_dungeon_gen_invalid_args(TestCaseContext *ctx)
{
    DungeonMatrix matrix = {0};
    DungeonGenConfig cfg = dungeon_gen_config_default();
    DungeonGenResult res = {0};

    TEST_CHECK_RESULT(ctx, dungeon_gen_execute(NULL, &cfg, &res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_gen_execute(&matrix, NULL, &res), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_gen_execute(&matrix, &cfg, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_gen_cases[] = {
    {TEST_CASE_DUNGEON_GEN_NOMINAL, test_dungeon_gen_nominal},
    {TEST_CASE_DUNGEON_GEN_SEEDS, test_dungeon_gen_different_seeds},
    {TEST_CASE_DUNGEON_GEN_INVALID_ARGS, test_dungeon_gen_invalid_args}};

void test_dungeon_gen_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_GEN_SUITE_NAME;
    suite.cases = k_dungeon_gen_cases;
    suite.case_count = sizeof(k_dungeon_gen_cases) / sizeof(k_dungeon_gen_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
