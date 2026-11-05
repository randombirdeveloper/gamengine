#include "game/test_dungeon_save.h"
#include <stddef.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_save.h"
#include "game/test_dungeon_save_defs.h"

static void test_save_roundtrip(TestCaseContext *ctx)
{
    DungeonSaveData original;
    original.magic = 0U;
    original.version = 0U;
    original.floor = TEST_SAVE_FLOOR;
    original.gold = TEST_SAVE_GOLD;
    original.weapon_tier = TEST_SAVE_WEAPON_TIER;
    original.enchantment = TEST_SAVE_ENCHANT;
    original.player_health = TEST_SAVE_HP;
    original.player_max_health = TEST_SAVE_MAX_HP;

    uint8_t buffer[DUNGEON_SAVE_BUFFER_SIZE] = {0};
    size_t written = 0U;
    TEST_CHECK_OK(ctx, dungeon_save_serialize(&original, buffer, sizeof(buffer), &written));
    TEST_CHECK_SIZE_EQ(ctx, written, sizeof(DungeonSaveData));

    DungeonSaveData restored;
    TEST_CHECK_OK(ctx, dungeon_save_deserialize(buffer, written, &restored));
    TEST_CHECK_U32_EQ(ctx, restored.magic, DUNGEON_SAVE_MAGIC);
    TEST_CHECK_U32_EQ(ctx, restored.version, DUNGEON_SAVE_VERSION);
    TEST_CHECK_U32_EQ(ctx, restored.floor, TEST_SAVE_FLOOR);
    TEST_CHECK_U32_EQ(ctx, restored.gold, TEST_SAVE_GOLD);
    TEST_CHECK_U32_EQ(ctx, restored.weapon_tier, TEST_SAVE_WEAPON_TIER);
    TEST_CHECK_U32_EQ(ctx, restored.enchantment, TEST_SAVE_ENCHANT);
    TEST_CHECK_FLOAT_NEAR(ctx, restored.player_health, TEST_SAVE_HP, TEST_SAVE_EPSILON);
    TEST_CHECK_FLOAT_NEAR(ctx, restored.player_max_health, TEST_SAVE_MAX_HP, TEST_SAVE_EPSILON);
}

static void test_save_corrupt_and_capacity(TestCaseContext *ctx)
{
    DungeonSaveData data = {0};
    uint8_t buffer[DUNGEON_SAVE_BUFFER_SIZE] = {0};
    size_t written = 0U;

    TEST_CHECK_RESULT(ctx, dungeon_save_serialize(&data, buffer, sizeof(DungeonSaveData) - 1U, &written), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_OK(ctx, dungeon_save_serialize(&data, buffer, sizeof(buffer), &written));

    buffer[0] = 0x00U;
    DungeonSaveData out_data;
    TEST_CHECK_RESULT(ctx, dungeon_save_deserialize(buffer, written, &out_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_save_deserialize(buffer, sizeof(DungeonSaveData) - 1U, &out_data), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static void test_save_invalid_args(TestCaseContext *ctx)
{
    DungeonSaveData data = {0};
    uint8_t buffer[16] = {0};
    size_t written = 0U;

    TEST_CHECK_RESULT(ctx, dungeon_save_serialize(NULL, buffer, 16U, &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_save_serialize(&data, NULL, 16U, &written), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_save_serialize(&data, buffer, 16U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_save_deserialize(NULL, 16U, &data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_save_deserialize(buffer, 16U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_save_cases[] = {
    {TEST_CASE_DUNGEON_SAVE_ROUNDTRIP, test_save_roundtrip},
    {TEST_CASE_DUNGEON_SAVE_CORRUPT, test_save_corrupt_and_capacity},
    {TEST_CASE_DUNGEON_SAVE_INVALID, test_save_invalid_args}};

void test_dungeon_save_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_SAVE_SUITE_NAME;
    suite.cases = k_dungeon_save_cases;
    suite.case_count = sizeof(k_dungeon_save_cases) / sizeof(k_dungeon_save_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
