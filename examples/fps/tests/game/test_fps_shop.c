#include "game/test_fps_shop.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_player.h"
#include "game/fps_shop.h"
#include "game/fps_weapon.h"
#include "game/test_fps_shop_defs.h"

static void test_catalog(TestCaseContext *ctx)
{
    const FpsShopEntry *glock = fps_shop_get_entry(FPS_SHOP_ITEM_GLOCK);
    TEST_CHECK_NOT_NULL(ctx, glock);
    TEST_CHECK_U32_EQ(ctx, glock->price, FPS_SHOP_PRICE_GLOCK);
    TEST_CHECK_NULL(ctx, fps_shop_get_entry(FPS_SHOP_ITEM_COUNT));
}

static void test_purchase(TestCaseContext *ctx)
{
    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_zero()));
    player.cash = 1000U;
    player.armor = 0U;
    player.health = 50U;

    FpsThrowableWorld throwables = {0};

    FpsWeaponSettings settings = FIXTURE_FPS_SETTINGS;
    FpsWeaponInventory inv = {0};
    TEST_CHECK_OK(ctx, fps_weapon_inventory_init(&inv, &settings));
    for (uint32_t i = 0; i < FPS_WEAPON_COUNT; ++i) {
        inv.slots[i].is_unlocked = (i == FPS_WEAPON_KNIFE);
    }

    TEST_CHECK_TRUE(ctx, fps_shop_can_purchase(&player, &inv, &throwables, FPS_SHOP_ITEM_GLOCK));
    TEST_CHECK_OK(ctx, fps_shop_purchase(&player, &inv, &throwables, FPS_SHOP_ITEM_GLOCK));
    TEST_CHECK_U32_EQ(ctx, player.cash, 1000U - FPS_SHOP_PRICE_GLOCK);
    TEST_CHECK_TRUE(ctx, inv.slots[FPS_WEAPON_GLOCK].is_unlocked);

    TEST_CHECK_FALSE(ctx, fps_shop_can_purchase(&player, &inv, &throwables, FPS_SHOP_ITEM_GLOCK));

    TEST_CHECK_OK(ctx, fps_shop_purchase(&player, &inv, &throwables, FPS_SHOP_ITEM_ARMOR_LIGHT));
    TEST_CHECK_U32_EQ(ctx, player.armor, 50U);

    TEST_CHECK_OK(ctx, fps_shop_purchase(&player, &inv, &throwables, FPS_SHOP_ITEM_MEDKIT));
    TEST_CHECK_U32_EQ(ctx, player.health, 100U);

    TEST_CHECK_TRUE(ctx, fps_shop_can_purchase(&player, &inv, &throwables, FPS_SHOP_ITEM_GRENADE));
    TEST_CHECK_OK(ctx, fps_shop_purchase(&player, &inv, &throwables, FPS_SHOP_ITEM_GRENADE));
    TEST_CHECK_U32_EQ(ctx, throwables.inventory[FPS_THROWABLE_KIND_GRENADE], 1U);
}

static void test_guards(TestCaseContext *ctx)
{
    TEST_CHECK_FALSE(ctx, fps_shop_can_purchase(NULL, NULL, NULL, FPS_SHOP_ITEM_GLOCK));
    TEST_CHECK_RESULT(ctx, fps_shop_purchase(NULL, NULL, NULL, FPS_SHOP_ITEM_GLOCK), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_shop_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_SHOP_CASE_CATALOG, test_catalog},
        {TEST_FPS_SHOP_CASE_PURCHASE, test_purchase},
        {TEST_FPS_SHOP_CASE_GUARDS, test_guards}
    };
    TestSuiteDesc suite = {TEST_FPS_SHOP_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
