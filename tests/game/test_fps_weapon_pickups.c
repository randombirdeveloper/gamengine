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
    uint32_t result = FPS_PICKUP_RESULT_NONE;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->weapons.slots[FPS_WEAPON_P90].is_unlocked = false;
    game->weapons.slots[FPS_WEAPON_GLOCK].is_unlocked = false;
    game->weapons.slots[FPS_WEAPON_SHOTGUN].is_unlocked = false;
    TEST_CHECK_OK(context, fps_weapon_pickups_init(&world, &config, game->player.position));

    FpsInteractionFocus focus = {0};
    TEST_CHECK_OK(context, fps_weapon_pickups_evaluate(&world, &game->weapons, &game->player, &game->hospital, &focus));
    TEST_CHECK_TRUE(context, focus.has_focus);
    TEST_CHECK_U32_EQ(context, focus.target_kind, FPS_FOCUS_TARGET_WEAPON_PICKUP);
    TEST_CHECK_U32_EQ(context, focus.action_kind, FPS_INTERACT_ACTION_WEAPON_PICKUP);

    bool valid = false;
    TEST_CHECK_OK(context, fps_weapon_pickups_revalidate(&world, &game->player, &focus, &valid));
    TEST_CHECK_TRUE(context, valid);

    uint32_t target_idx = focus.target_index;
    TEST_CHECK_OK(context, fps_weapon_pickups_interact(&world, &game->weapons, target_idx, &result));
    TEST_CHECK_U32_EQ(context, result, FPS_PICKUP_RESULT_UNLOCKED);
    TEST_CHECK_FALSE(context, world.items[target_idx].is_active);

    world.items[target_idx].is_active = true;
    game->weapons.slots[world.items[target_idx].weapon_type].reserve_ammo = FPS_U32_ZERO;
    TEST_CHECK_OK(context, fps_weapon_pickups_interact(&world, &game->weapons, target_idx, &result));
    TEST_CHECK_U32_EQ(context, result, FPS_PICKUP_RESULT_AMMO);
    TEST_CHECK_FALSE(context, world.items[target_idx].is_active);

    world.items[target_idx].is_active = true;
    uint32_t wtype = world.items[target_idx].weapon_type;
    game->weapons.slots[wtype].reserve_ammo = game->weapons.settings.weapons[wtype].reserve_ammo;
    TEST_CHECK_OK(context, fps_weapon_pickups_interact(&world, &game->weapons, target_idx, &result));
    TEST_CHECK_U32_EQ(context, result, FPS_PICKUP_RESULT_FULL);
    TEST_CHECK_TRUE(context, world.items[target_idx].is_active);

    TEST_CHECK_RESULT(context, fps_weapon_pickups_init(NULL, &config, game->player.position), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_weapon_pickups_interact(&world, &game->weapons, FPS_WEAPON_PICKUP_CAPACITY, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_weapon_pickups_evaluate(NULL, &game->weapons, &game->player, &game->hospital, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_weapon_pickups_revalidate(NULL, &game->player, &focus, &valid), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_weapon_pickups_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_PICKUPS_CASE, test_pickups}};
    TestSuiteDesc suite = {TEST_PICKUPS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
