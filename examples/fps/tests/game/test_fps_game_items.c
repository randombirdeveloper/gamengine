#include "game/test_fps_game_items.h"
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_items.h"
#include "game/test_fps_game_items_defs.h"

static void test_items(TestCaseContext *context)
{
    FpsGame *game = NULL;
    FpsGameInput input = {0};
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    TEST_CHECK_OK(context, fps_game_items_step_actions(game, &input, TEST_GAME_ITEMS_STEP, NULL));
    TEST_CHECK_RESULT(context, fps_game_items_step_actions(NULL, &input, TEST_GAME_ITEMS_STEP, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_game_items_step_actions(game, NULL, TEST_GAME_ITEMS_STEP, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void setup_items_tuning(FpsGame *game)
{
    FpsThrowableTuning *t = &game->interaction_tuning.throwable;
    t->gravity = TEST_GAME_ITEMS_GRAVITY;
    t->drag = TEST_GAME_ITEMS_DRAG;
    t->bounce = TEST_GAME_ITEMS_BOUNCE;
    t->floor_y = TEST_GAME_ITEMS_FLOOR;
    t->kinds[FPS_THROWABLE_KIND_GRENADE].throw_speed = TEST_GAME_ITEMS_SPEED;
    t->kinds[FPS_THROWABLE_KIND_GRENADE].upward_speed = TEST_GAME_ITEMS_UP;
    t->kinds[FPS_THROWABLE_KIND_GRENADE].fuse_seconds = TEST_GAME_ITEMS_FUSE;
    t->kinds[FPS_THROWABLE_KIND_FLASH].throw_speed = TEST_GAME_ITEMS_SPEED;
    t->kinds[FPS_THROWABLE_KIND_FLASH].upward_speed = TEST_GAME_ITEMS_UP;
    t->kinds[FPS_THROWABLE_KIND_FLASH].fuse_seconds = TEST_GAME_ITEMS_FUSE;
    t->grenade_radius = TEST_GAME_ITEMS_RADIUS;
    t->flash_radius = TEST_GAME_ITEMS_FLASH_RADIUS;
    t->flash_seconds = TEST_GAME_ITEMS_FLASH_SEC;
    t->model_scale = TEST_GAME_ITEMS_SCALE;
    t->grenade_damage = TEST_GAME_ITEMS_DAMAGE;
    t->initial_grenades = TEST_GAME_ITEMS_INIT_CNT;
    t->initial_flashes = TEST_GAME_ITEMS_INIT_CNT;
    t->flash.occluded_factor = TEST_GAME_ITEMS_BOUNCE;
    t->flash.facing_weight = TEST_GAME_ITEMS_BOUNCE;
    t->flash.monster_blind_seconds = TEST_GAME_ITEMS_FLASH_SEC;
    t->flash.monster_blind_speed_factor = TEST_GAME_ITEMS_SCALE;
    t->flash.monster_blind_min_falloff = TEST_GAME_ITEMS_FLOOR;
    t->feedback.grenade_light_radius = TEST_GAME_ITEMS_RADIUS;
    t->feedback.grenade_light_seconds = TEST_GAME_ITEMS_FUSE;
    t->feedback.grenade_shake_amplitude_degrees = TEST_GAME_ITEMS_UP;
    t->feedback.grenade_shake_seconds = TEST_GAME_ITEMS_FUSE;
    t->feedback.grenade_shake_radius = TEST_GAME_ITEMS_RADIUS;
    t->feedback.flash_light_radius = TEST_GAME_ITEMS_RADIUS;
    t->feedback.flash_sphere_seconds = TEST_GAME_ITEMS_FUSE;
    t->feedback.audible_radius = TEST_GAME_ITEMS_SPEED;
    t->feedback.grenade_particle_count = TEST_GAME_ITEMS_INIT_CNT;
    game->has_interaction_tuning = true;
}

static void test_kinetic_throw_weapon_and_rock(TestCaseContext *context)
{
    FpsGame *game = NULL;
    FpsGameInput input = {0};
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    setup_items_tuning(game);
    TEST_CHECK_OK(context, fps_throwables_init(&game->throwables, &game->interaction_tuning.throwable));
    FpsWeaponPickupTuning pt = {
        TEST_GAME_ITEMS_REACH, TEST_GAME_ITEMS_CONE, TEST_GAME_ITEMS_FWD,
        TEST_GAME_ITEMS_SPACE, TEST_GAME_ITEMS_FLOOR, TEST_GAME_ITEMS_AMMO
    };
    TEST_CHECK_OK(context, fps_weapon_pickups_init(&game->weapon_pickups, &pt, game->player.position));
    TEST_CHECK_OK(context, fps_monster_init(
        &game->monsters[INDEX_FIRST], FPS_MONSTER_ZOMBIE,
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_GAME_ITEMS_MONSTER_Z), FPS_U32_ZERO));
    game->monsters[INDEX_FIRST].generation = FPS_U32_ONE;
    game->monster_count = FPS_U32_ONE;
    uint32_t initial_hp = game->monsters[INDEX_FIRST].health;

    game->weapons.active_slot = FPS_WEAPON_AK47;
    game->weapons.slots[FPS_WEAPON_AK47].is_unlocked = true;
    game->weapons.slots[FPS_WEAPON_AK47].current_mag = TEST_GAME_ITEMS_PARTIAL_MAG;
    game->weapons.slots[FPS_WEAPON_AK47].reserve_ammo = TEST_GAME_ITEMS_PARTIAL_RESERVE;
    input.throw_weapon = true;
    TEST_CHECK_OK(context, fps_game_items_step_actions(game, &input, TEST_GAME_ITEMS_LONG_STEP, NULL));
    input.throw_weapon = false;
    TEST_CHECK_OK(context, fps_game_items_step_actions(game, &input, TEST_GAME_ITEMS_LONG_STEP, NULL));
    TEST_CHECK_TRUE(context, game->monsters[INDEX_FIRST].health < initial_hp);
    TEST_CHECK_U32_EQ(context, game->monsters[INDEX_FIRST].ai_state, FPS_AI_STATE_HURT);
    bool found_dropped_ak = false;
    for (uint32_t i = FPS_WEAPON_PICKUP_INITIAL_COUNT; i < FPS_WEAPON_PICKUP_CAPACITY; i += FPS_U32_ONE) {
        const FpsWeaponPickup *p = &game->weapon_pickups.items[i];
        if (p->is_active && !p->is_rock && p->weapon_type == FPS_WEAPON_AK47) {
            TEST_CHECK_U32_EQ(context, p->current_mag, TEST_GAME_ITEMS_PARTIAL_MAG);
            TEST_CHECK_U32_EQ(context, p->ammo_amount, TEST_GAME_ITEMS_PARTIAL_RESERVE);
            found_dropped_ak = true;
        }
    }
    TEST_CHECK_TRUE(context, found_dropped_ak);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_game_items_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_GAME_ITEMS_CASE, test_items},
        {TEST_GAME_ITEMS_KINETIC_CASE, test_kinetic_throw_weapon_and_rock}
    };
    TestSuiteDesc suite = {TEST_GAME_ITEMS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
