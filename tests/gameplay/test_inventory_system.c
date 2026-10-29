#include "gameplay/test_inventory_system.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "framework/test_runner.h"
#include "gameplay/gameplay_defs.h"
#include "gameplay/inventory_system.h"
#include "gameplay/test_inventory_system_defs.h"

static void test_inventory_add_and_stack(TestCaseContext *ctx)
{
    InventoryContainer inv;
    TEST_CHECK_OK(ctx, inventory_init(&inv, ctx->allocator, TEST_INV_CAPACITY, TEST_INV_MAX_WEIGHT));
    TEST_CHECK_U32_EQ(ctx, inv.capacity, TEST_INV_CAPACITY);

    InventoryItem potion;
    memset(&potion, (int)GAMEPLAY_U32_ZERO, sizeof(InventoryItem));
    potion.id = TEST_ITEM_ID_POTION;
    potion.category = ITEM_CAT_CONSUMABLE;
    potion.rarity = ITEM_RARITY_COMMON;
    potion.count = TEST_ITEM_COUNT_INITIAL;
    potion.max_stack = GAMEPLAY_MAX_STACK_SIZE;
    potion.weight = TEST_ITEM_WEIGHT_POTION;

    uint32_t slot_idx = GAMEPLAY_U32_ZERO;
    TEST_CHECK_OK(ctx, inventory_add_item(&inv, &potion, &slot_idx));
    TEST_CHECK_U32_EQ(ctx, slot_idx, GAMEPLAY_U32_ZERO);

    TEST_CHECK_OK(ctx, inventory_add_item(&inv, &potion, &slot_idx));
    TEST_CHECK_U32_EQ(ctx, slot_idx, GAMEPLAY_U32_ZERO);

    const InventorySlot *slot = NULL;
    TEST_CHECK_OK(ctx, inventory_get_slot(&inv, GAMEPLAY_U32_ZERO, &slot));
    TEST_CHECK_TRUE(ctx, slot != NULL);
    TEST_CHECK_TRUE(ctx, slot->is_occupied);
    TEST_CHECK_U32_EQ(ctx, slot->item.count, TEST_ITEM_COUNT_INITIAL + TEST_ITEM_COUNT_INITIAL);

    TEST_CHECK_OK(ctx, inventory_cleanup(&inv));
}

static void test_inventory_remove_and_weight(TestCaseContext *ctx)
{
    InventoryContainer inv;
    TEST_CHECK_OK(ctx, inventory_init(&inv, ctx->allocator, TEST_INV_CAPACITY, TEST_INV_MAX_WEIGHT));

    InventoryItem sword;
    memset(&sword, (int)GAMEPLAY_U32_ZERO, sizeof(InventoryItem));
    sword.id = TEST_ITEM_ID_SWORD;
    sword.category = ITEM_CAT_WEAPON;
    sword.rarity = ITEM_RARITY_RARE;
    sword.count = GAMEPLAY_U32_ONE;
    sword.max_stack = GAMEPLAY_U32_ONE;
    sword.weight = TEST_ITEM_WEIGHT_POTION;

    uint32_t slot_idx = GAMEPLAY_U32_ZERO;
    TEST_CHECK_OK(ctx, inventory_add_item(&inv, &sword, &slot_idx));
    TEST_CHECK_TRUE(ctx, inv.current_weight > GAMEPLAY_F32_ZERO);

    TEST_CHECK_OK(ctx, inventory_remove_item(&inv, slot_idx, GAMEPLAY_U32_ONE));
    TEST_CHECK_TRUE(ctx, inv.current_weight == GAMEPLAY_F32_ZERO);

    const InventorySlot *slot = NULL;
    TEST_CHECK_OK(ctx, inventory_get_slot(&inv, slot_idx, &slot));
    TEST_CHECK_FALSE(ctx, slot->is_occupied);

    TEST_CHECK_OK(ctx, inventory_cleanup(&inv));
}

static void test_inventory_split_and_swap(TestCaseContext *ctx)
{
    InventoryContainer inv;
    TEST_CHECK_OK(ctx, inventory_init(&inv, ctx->allocator, TEST_INV_CAPACITY, TEST_INV_MAX_WEIGHT));

    InventoryItem potion;
    memset(&potion, (int)GAMEPLAY_U32_ZERO, sizeof(InventoryItem));
    potion.id = TEST_ITEM_ID_POTION;
    potion.category = ITEM_CAT_CONSUMABLE;
    potion.rarity = ITEM_RARITY_COMMON;
    potion.count = TEST_ITEM_COUNT_INITIAL;
    potion.max_stack = GAMEPLAY_MAX_STACK_SIZE;
    potion.weight = TEST_ITEM_WEIGHT_POTION;

    uint32_t slot_idx = GAMEPLAY_U32_ZERO;
    TEST_CHECK_OK(ctx, inventory_add_item(&inv, &potion, &slot_idx));

    TEST_CHECK_OK(ctx, inventory_split_stack(&inv, GAMEPLAY_U32_ZERO, GAMEPLAY_U32_ONE, TEST_ITEM_COUNT_SPLIT));

    const InventorySlot *s0 = NULL;
    const InventorySlot *s1 = NULL;
    TEST_CHECK_OK(ctx, inventory_get_slot(&inv, GAMEPLAY_U32_ZERO, &s0));
    TEST_CHECK_OK(ctx, inventory_get_slot(&inv, GAMEPLAY_U32_ONE, &s1));
    TEST_CHECK_U32_EQ(ctx, s0->item.count, TEST_ITEM_COUNT_INITIAL - TEST_ITEM_COUNT_SPLIT);
    TEST_CHECK_U32_EQ(ctx, s1->item.count, TEST_ITEM_COUNT_SPLIT);

    TEST_CHECK_OK(ctx, inventory_swap_slots(&inv, GAMEPLAY_U32_ZERO, GAMEPLAY_U32_ONE));
    TEST_CHECK_OK(ctx, inventory_get_slot(&inv, GAMEPLAY_U32_ZERO, &s0));
    TEST_CHECK_U32_EQ(ctx, s0->item.count, TEST_ITEM_COUNT_SPLIT);

    uint32_t found_idx = GAMEPLAY_U32_ZERO;
    TEST_CHECK_OK(ctx, inventory_find_item_by_id(&inv, TEST_ITEM_ID_POTION, &found_idx));
    TEST_CHECK_U32_EQ(ctx, found_idx, GAMEPLAY_U32_ZERO);

    TEST_CHECK_OK(ctx, inventory_cleanup(&inv));
}

static void test_inventory_invalid_arguments(TestCaseContext *ctx)
{
    InventoryContainer inv;
    TEST_CHECK_OK(ctx, inventory_init(&inv, ctx->allocator, TEST_INV_CAPACITY, TEST_INV_MAX_WEIGHT));

    TEST_CHECK_RESULT(ctx, inventory_init(NULL, ctx->allocator, TEST_INV_CAPACITY, TEST_INV_MAX_WEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, inventory_init(&inv, NULL, TEST_INV_CAPACITY, TEST_INV_MAX_WEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, inventory_init(&inv, ctx->allocator, GAMEPLAY_U32_ZERO, TEST_INV_MAX_WEIGHT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, inventory_cleanup(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, inventory_add_item(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, inventory_remove_item(NULL, GAMEPLAY_U32_ZERO, GAMEPLAY_U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, inventory_remove_item(&inv, TEST_INV_CAPACITY, GAMEPLAY_U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, inventory_split_stack(NULL, GAMEPLAY_U32_ZERO, GAMEPLAY_U32_ONE, GAMEPLAY_U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, inventory_swap_slots(NULL, GAMEPLAY_U32_ZERO, GAMEPLAY_U32_ONE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, inventory_find_item_by_id(NULL, TEST_ITEM_ID_POTION, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, inventory_get_slot(NULL, GAMEPLAY_U32_ZERO, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, inventory_cleanup(&inv));
}

static const TestCaseDesc k_inv_cases[] = {
    {TEST_CASE_INV_ADD, test_inventory_add_and_stack},
    {TEST_CASE_INV_REMOVE, test_inventory_remove_and_weight},
    {TEST_CASE_INV_SPLIT, test_inventory_split_and_swap},
    {TEST_CASE_INV_INVALID, test_inventory_invalid_arguments}
};

void test_inventory_system_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite;
    memset(&suite, (int)GAMEPLAY_U32_ZERO, sizeof(TestSuiteDesc));
    suite.suite_name = TEST_INVENTORY_SUITE_NAME;
    suite.cases = k_inv_cases;
    suite.case_count = sizeof(k_inv_cases) / sizeof(k_inv_cases[GAMEPLAY_U32_ZERO]);
    test_runner_register_suite(runner, &suite);
}
