#include "game/test_fps_weapon_pickups.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_weapon_pickups.h"
#include "game/test_fps_weapon_pickups_defs.h"

static void test_pickups(TestCaseContext *context)
{
    FpsGame *game = NULL;
    FpsWeaponPickupWorld world = {0};
    FpsWeaponPickupTuning config = {
        TEST_PICKUP_REACH, TEST_PICKUP_CONE, TEST_PICKUP_FORWARD,
        TEST_PICKUP_SPACING, TEST_PICKUP_FLOOR, TEST_PICKUP_AMMO
    };
    bool taken = false;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    TEST_CHECK_OK(context, fps_weapon_pickups_init(&world, &config, game->player.position));
    game->weapons.slots[FPS_WEAPON_AK47].reserve_ammo = FPS_U32_ZERO;
    TEST_CHECK_OK(context, fps_weapon_pickups_interact(&world, &game->weapons,
        FPS_WEAPON_AK47, true, &taken));
    TEST_CHECK_TRUE(context, taken);
    TEST_CHECK_FALSE(context, world.items[FPS_WEAPON_AK47].is_active);
    TEST_CHECK_RESULT(context, fps_weapon_pickups_init(NULL, &config, game->player.position),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_weapon_pickups_interact(&world, &game->weapons,
        FPS_WEAPON_PICKUP_CAPACITY, true, &taken), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_weapon_pickups_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_PICKUPS_CASE, test_pickups}};
    TestSuiteDesc suite = {TEST_PICKUPS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
