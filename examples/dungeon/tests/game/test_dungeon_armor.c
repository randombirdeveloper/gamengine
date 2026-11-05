#include "game/test_dungeon_armor.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/dungeon_armor.h"
#include "game/test_dungeon_armor_defs.h"

static void test_armor_mitigation(TestCaseContext *ctx)
{
    DungeonArmor armor;
    TEST_CHECK_OK(ctx, dungeon_armor_init(&armor, DUNGEON_ARMOR_IRON_PLATE));
    TEST_CHECK_U32_EQ(ctx, armor.defense, DUNGEON_ARMOR_IRON_DEFENSE);
    TEST_CHECK_U32_EQ(ctx, armor.durability, DUNGEON_ARMOR_DURABILITY_MAX);

    uint32_t final_dmg = 0U;
    TEST_CHECK_OK(ctx, dungeon_armor_mitigate(&armor, TEST_RAW_DAMAGE_HIGH, &final_dmg));
    TEST_CHECK_U32_EQ(ctx, final_dmg, TEST_RAW_DAMAGE_HIGH - DUNGEON_ARMOR_IRON_DEFENSE);
    TEST_CHECK_U32_EQ(ctx, armor.durability, DUNGEON_ARMOR_DURABILITY_MAX - DUNGEON_ARMOR_DEGRADE_STEP);

    TEST_CHECK_OK(ctx, dungeon_armor_mitigate(&armor, TEST_RAW_DAMAGE_LOW, &final_dmg));
    TEST_CHECK_U32_EQ(ctx, final_dmg, DUNGEON_ARMOR_MIN_DAMAGE);
}

static void test_armor_names(TestCaseContext *ctx)
{
    const char *name = NULL;
    TEST_CHECK_OK(ctx, dungeon_armor_get_name(DUNGEON_ARMOR_DRAGON_SCALE, &name));
    TEST_CHECK_NOT_NULL(ctx, name);

    TEST_CHECK_OK(ctx, dungeon_armor_get_name(DUNGEON_ARMOR_NONE, &name));
    TEST_CHECK_NOT_NULL(ctx, name);
}

static void test_armor_invalid_args(TestCaseContext *ctx)
{
    uint32_t dmg = 0U;
    const char *name = NULL;
    TEST_CHECK_RESULT(ctx, dungeon_armor_init(NULL, DUNGEON_ARMOR_LEATHER), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_armor_mitigate(NULL, 10U, &dmg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_armor_get_name(DUNGEON_ARMOR_TYPE_COUNT, &name), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_dungeon_armor_cases[] = {
    {TEST_CASE_DUNGEON_ARMOR_MITIGATION, test_armor_mitigation},
    {TEST_CASE_DUNGEON_ARMOR_NAMES, test_armor_names},
    {TEST_CASE_DUNGEON_ARMOR_INVALID, test_armor_invalid_args}
};

static const TestSuiteDesc k_dungeon_armor_suite = {
    TEST_DUNGEON_ARMOR_SUITE_NAME,
    k_dungeon_armor_cases,
    sizeof(k_dungeon_armor_cases) / sizeof(k_dungeon_armor_cases[0])
};

void test_dungeon_armor_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_dungeon_armor_suite);
}
