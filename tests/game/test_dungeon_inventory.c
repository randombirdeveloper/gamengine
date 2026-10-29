#include "game/test_dungeon_inventory.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_inventory.h"
#include "game/test_dungeon_inventory_defs.h"

static void test_dungeon_inventory_gold_and_items(TestCaseContext *ctx)
{
    DungeonInventory inv = {0};
    TEST_CHECK_OK(ctx, dungeon_inventory_init(&inv));
    TEST_CHECK_U32_EQ(ctx, inv.gold, DUNGEON_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, inv.slot_count, DUNGEON_U32_ZERO);

    TEST_CHECK_OK(ctx, dungeon_inventory_add_gold(&inv, TEST_INV_START_GOLD));
    TEST_CHECK_U32_EQ(ctx, inv.gold, TEST_INV_START_GOLD);

    TEST_CHECK_OK(ctx, dungeon_inventory_spend_gold(&inv, TEST_INV_SPEND_AMOUNT));
    TEST_CHECK_U32_EQ(ctx, inv.gold, TEST_INV_START_GOLD - TEST_INV_SPEND_AMOUNT);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_spend_gold(&inv, TEST_INV_EXCESS_SPEND), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);

    TEST_CHECK_OK(ctx, dungeon_inventory_add_item(&inv, DUNGEON_ITEM_TYPE_POTION_HEALTH));
    TEST_CHECK_OK(ctx, dungeon_inventory_add_item(&inv, DUNGEON_ITEM_TYPE_RUNE_FIRE));
    TEST_CHECK_U32_EQ(ctx, inv.slot_count, DUNGEON_U32_TWO);

    TEST_CHECK_TRUE(ctx, dungeon_inventory_has_item(&inv, DUNGEON_ITEM_TYPE_POTION_HEALTH));
    TEST_CHECK_TRUE(ctx, dungeon_inventory_has_item(&inv, DUNGEON_ITEM_TYPE_RUNE_FIRE));
    TEST_CHECK_FALSE(ctx, dungeon_inventory_has_item(&inv, DUNGEON_ITEM_TYPE_RUNE_ICE));

    uint32_t slot_item = DUNGEON_ITEM_TYPE_NONE;
    TEST_CHECK_OK(ctx, dungeon_inventory_get_slot(&inv, DUNGEON_U32_ZERO, &slot_item));
    TEST_CHECK_U32_EQ(ctx, slot_item, DUNGEON_ITEM_TYPE_POTION_HEALTH);
}

static void test_dungeon_inventory_use_and_upgrade(TestCaseContext *ctx)
{
    DungeonInventory inv = {0};
    TEST_CHECK_OK(ctx, dungeon_inventory_init(&inv));
    TEST_CHECK_OK(ctx, dungeon_inventory_add_gold(&inv, TEST_INV_START_GOLD));

    TEST_CHECK_OK(ctx, dungeon_inventory_add_item(&inv, DUNGEON_ITEM_TYPE_POTION_HEALTH));
    TEST_CHECK_OK(ctx, dungeon_inventory_add_item(&inv, DUNGEON_ITEM_TYPE_RUNE_LIGHTNING));

    float heal_amount = DUNGEON_F32_ZERO;
    uint32_t enchant = DUNGEON_ENCHANT_NONE;
    TEST_CHECK_OK(ctx, dungeon_inventory_use_item(&inv, DUNGEON_U32_ZERO, &heal_amount, &enchant));
    TEST_CHECK_TRUE(ctx, heal_amount == DUNGEON_POTION_HEAL_AMOUNT);
    TEST_CHECK_U32_EQ(ctx, inv.slot_count, DUNGEON_U32_ONE);

    heal_amount = DUNGEON_F32_ZERO;
    enchant = DUNGEON_ENCHANT_NONE;
    TEST_CHECK_OK(ctx, dungeon_inventory_use_item(&inv, DUNGEON_U32_ZERO, &heal_amount, &enchant));
    TEST_CHECK_U32_EQ(ctx, enchant, DUNGEON_ENCHANT_LIGHTNING);
    TEST_CHECK_U32_EQ(ctx, inv.weapon.enchantment, DUNGEON_ENCHANT_LIGHTNING);

    TEST_CHECK_OK(ctx, dungeon_inventory_upgrade_weapon(&inv));
    TEST_CHECK_U32_EQ(ctx, inv.weapon.tier, DUNGEON_WEAPON_TIER_SWORD);
    TEST_CHECK_U32_EQ(ctx, inv.gold, TEST_INV_START_GOLD - DUNGEON_UPGRADE_COST_SWORD);
}

static void test_dungeon_inventory_invalid_args(TestCaseContext *ctx)
{
    DungeonInventory inv = {0};
    float heal = DUNGEON_F32_ZERO;
    uint32_t enchant = DUNGEON_ENCHANT_NONE;
    uint32_t item = DUNGEON_ITEM_TYPE_NONE;

    TEST_CHECK_RESULT(ctx, dungeon_inventory_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_add_gold(NULL, TEST_INV_START_GOLD), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_spend_gold(NULL, TEST_INV_START_GOLD), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_add_item(NULL, DUNGEON_ITEM_TYPE_POTION_HEALTH), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_add_item(&inv, DUNGEON_ITEM_TYPE_NONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_use_item(NULL, DUNGEON_U32_ZERO, &heal, &enchant), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_use_item(&inv, TEST_INV_OUT_OF_BOUNDS_SLOT, &heal, &enchant), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_get_slot(NULL, DUNGEON_U32_ZERO, &item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_inventory_get_slot(&inv, TEST_INV_OUT_OF_BOUNDS_SLOT, &item), ENGINE_RESULT_ERR_NOT_FOUND);
}

static const TestCaseDesc k_dungeon_inv_cases[] = {
    {TEST_CASE_DUNGEON_INV_GOLD_ITEMS, test_dungeon_inventory_gold_and_items},
    {TEST_CASE_DUNGEON_INV_USE_UPGRADE, test_dungeon_inventory_use_and_upgrade},
    {TEST_CASE_DUNGEON_INV_INVALID_ARGS, test_dungeon_inventory_invalid_args}};

void test_dungeon_inventory_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_INV_SUITE_NAME;
    suite.cases = k_dungeon_inv_cases;
    suite.case_count = sizeof(k_dungeon_inv_cases) / sizeof(k_dungeon_inv_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
