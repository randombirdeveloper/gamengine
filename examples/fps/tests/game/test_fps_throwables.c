#include "game/test_fps_throwables.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital.h"
#include "game/fps_player.h"
#include "game/fps_throwables.h"
#include "game/test_fps_throwables_defs.h"

static FpsThrowableTuning tuning(void)
{
    FpsThrowableTuning t = {0};
    t.gravity = TEST_THROWABLE_GRAVITY;
    t.drag = TEST_THROWABLE_DRAG;
    t.bounce = TEST_THROWABLE_BOUNCE;
    t.floor_y = TEST_THROWABLE_FLOOR;
    t.kinds[FPS_THROWABLE_KIND_GRENADE].throw_speed = TEST_THROWABLE_GRENADE_SPEED;
    t.kinds[FPS_THROWABLE_KIND_GRENADE].upward_speed = TEST_THROWABLE_GRENADE_UP;
    t.kinds[FPS_THROWABLE_KIND_GRENADE].fuse_seconds = TEST_THROWABLE_GRENADE_FUSE;
    t.kinds[FPS_THROWABLE_KIND_FLASH].throw_speed = TEST_THROWABLE_FLASH_SPEED;
    t.kinds[FPS_THROWABLE_KIND_FLASH].upward_speed = TEST_THROWABLE_FLASH_UP;
    t.kinds[FPS_THROWABLE_KIND_FLASH].fuse_seconds = TEST_THROWABLE_FLASH_FUSE;
    t.grenade_radius = TEST_THROWABLE_RADIUS;
    t.flash_radius = TEST_THROWABLE_FLASH_RADIUS;
    t.flash_seconds = TEST_THROWABLE_FLASH_SECONDS;
    t.model_scale = TEST_THROWABLE_SCALE;
    t.grenade_damage = TEST_THROWABLE_DAMAGE;
    t.initial_grenades = TEST_THROWABLE_COUNT;
    t.initial_flashes = TEST_THROWABLE_COUNT;
    t.flash.occluded_factor = 0.2f;
    t.flash.facing_weight = 0.6f;
    t.flash.monster_blind_seconds = 4.0f;
    t.flash.monster_blind_speed_factor = 0.35f;
    t.flash.monster_blind_min_falloff = 0.1f;
    t.feedback.grenade_light_radius = 12.0f;
    t.feedback.grenade_light_seconds = 0.3f;
    t.feedback.grenade_shake_amplitude_degrees = 4.5f;
    t.feedback.grenade_shake_seconds = 0.4f;
    t.feedback.grenade_shake_radius = 10.0f;
    t.feedback.flash_light_radius = 15.0f;
    t.feedback.flash_sphere_seconds = 0.25f;
    t.feedback.audible_radius = 35.0f;
    t.feedback.grenade_particle_count = 24U;
    return t;
}

static void test_throwables(TestCaseContext *context)
{
    FpsThrowableWorld world = {0};
    FpsThrowableTuning config = tuning();
    FpsPlayer player = {0};
    FpsHospital hospital = {0};
    FpsThrowableExplosionBatch batch = {0};
    bool thrown = false;
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_zero()));
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_throwables_init(&world, &config));
    TEST_CHECK_OK(context, fps_throwables_throw(&world, &player, FPS_THROWABLE_KIND_GRENADE, &thrown));
    TEST_CHECK_TRUE(context, thrown);
    TEST_CHECK_U32_EQ(context, world.inventory[FPS_THROWABLE_KIND_GRENADE], TEST_THROWABLE_COUNT - FPS_U32_ONE);
    TEST_CHECK_OK(context, fps_throwables_step(&world, &hospital, TEST_THROWABLE_STEP, &batch));
    TEST_CHECK_U32_EQ(context, batch.count, FPS_U32_ONE);
    TEST_CHECK_TRUE(context, world.items[batch.entries[INDEX_FIRST].slot].is_active);
    TEST_CHECK_OK(context, fps_throwables_acknowledge(&world, &batch.entries[INDEX_FIRST]));
    TEST_CHECK_FALSE(context, world.items[batch.entries[INDEX_FIRST].slot].is_active);
    TEST_CHECK_RESULT(context, fps_throwables_init(NULL, &config), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_throwables_throw(&world, NULL, FPS_THROWABLE_KIND_GRENADE, &thrown), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_throwables_step(&world, &hospital, -TEST_THROWABLE_STEP, &batch), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_throwables_acknowledge(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_throw_rock_and_weapon(TestCaseContext *context)
{
    FpsThrowableWorld world = {0};
    FpsThrowableTuning config = tuning();
    FpsPlayer player = {0};
    FpsHospital hospital = {0};
    FpsWeaponInventory weapons = {0};
    FpsThrowableExplosionBatch batch = {0};
    bool thrown = false;
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_zero()));
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_throwables_init(&world, &config));
    TEST_CHECK_U32_EQ(context, world.inventory[FPS_THROWABLE_KIND_ROCK], FPS_THROWABLE_INITIAL_ROCKS);
    world.inventory[FPS_THROWABLE_KIND_ROCK] = FPS_U32_ONE;
    TEST_CHECK_OK(context, fps_throwables_throw(&world, &player, FPS_THROWABLE_KIND_ROCK, &thrown));
    TEST_CHECK_TRUE(context, thrown);
    TEST_CHECK_U32_EQ(context, world.inventory[FPS_THROWABLE_KIND_ROCK], FPS_U32_ZERO);
    TEST_CHECK_OK(context, fps_throwables_step(&world, &hospital, TEST_THROWABLE_LONG_STEP, &batch));
    TEST_CHECK_U32_EQ(context, batch.count, FPS_U32_ONE);
    TEST_CHECK_U32_EQ(context, batch.entries[INDEX_FIRST].kind, FPS_THROWABLE_KIND_ROCK);
    TEST_CHECK_OK(context, fps_throwables_acknowledge(&world, &batch.entries[INDEX_FIRST]));

    weapons.active_slot = FPS_WEAPON_AK47;
    weapons.slots[FPS_WEAPON_AK47].is_unlocked = true;
    weapons.slots[FPS_WEAPON_AK47].current_mag = TEST_THROWABLE_WEAPON_MAG;
    weapons.slots[FPS_WEAPON_AK47].reserve_ammo = TEST_THROWABLE_WEAPON_RESERVE;
    weapons.slots[FPS_WEAPON_KNIFE].is_unlocked = true;
    TEST_CHECK_OK(context, fps_throwables_throw_weapon(&world, &player, &weapons, &thrown));
    TEST_CHECK_TRUE(context, thrown);
    TEST_CHECK_FALSE(context, weapons.slots[FPS_WEAPON_AK47].is_unlocked);
    TEST_CHECK_U32_EQ(context, weapons.active_slot, FPS_WEAPON_KNIFE);
    TEST_CHECK_OK(context, fps_throwables_throw_weapon(&world, &player, &weapons, &thrown));
    TEST_CHECK_FALSE(context, thrown);
    TEST_CHECK_OK(context, fps_throwables_step(&world, &hospital, TEST_THROWABLE_LONG_STEP, &batch));
    TEST_CHECK_U32_EQ(context, batch.count, FPS_U32_ONE);
    TEST_CHECK_U32_EQ(context, batch.entries[INDEX_FIRST].kind, FPS_THROWABLE_KIND_WEAPON);
    TEST_CHECK_U32_EQ(context, batch.entries[INDEX_FIRST].weapon_type, FPS_WEAPON_AK47);
    TEST_CHECK_U32_EQ(context, batch.entries[INDEX_FIRST].current_mag, TEST_THROWABLE_WEAPON_MAG);
    TEST_CHECK_U32_EQ(context, batch.entries[INDEX_FIRST].reserve_ammo, TEST_THROWABLE_WEAPON_RESERVE);
}

static void test_smoke_grenade(TestCaseContext *context)
{
    FpsThrowableWorld world = {0};
    FpsThrowableTuning config = tuning();
    FpsPlayer player = {0};
    FpsHospital hospital = {0};
    FpsThrowableExplosionBatch batch = {0};
    bool thrown = false;
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_zero()));
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_throwables_init(&world, &config));
    world.inventory[FPS_THROWABLE_KIND_SMOKE] = FPS_U32_ONE;
    TEST_CHECK_OK(context, fps_throwables_throw(&world, &player, FPS_THROWABLE_KIND_SMOKE, &thrown));
    TEST_CHECK_TRUE(context, thrown);
    TEST_CHECK_U32_EQ(context, world.inventory[FPS_THROWABLE_KIND_SMOKE], FPS_U32_ZERO);
    TEST_CHECK_OK(context, fps_throwables_step(&world, &hospital, TEST_THROWABLE_LONG_STEP + TEST_THROWABLE_LONG_STEP, &batch));
    TEST_CHECK_U32_EQ(context, batch.count, FPS_U32_ONE);
    TEST_CHECK_U32_EQ(context, batch.entries[INDEX_FIRST].kind, FPS_THROWABLE_KIND_SMOKE);
    TEST_CHECK_OK(context, fps_throwables_acknowledge(&world, &batch.entries[INDEX_FIRST]));

    Vec3 smoke_center = vec3_create(10.0f, 0.0f, 10.0f);
    TEST_CHECK_OK(context, fps_throwables_spawn_smoke(&world, smoke_center, 8.0f, 15.0f));
    TEST_CHECK_TRUE(context, fps_throwables_is_point_in_smoke(&world, smoke_center));
    TEST_CHECK_TRUE(context, fps_throwables_is_point_in_smoke(&world, vec3_create(12.0f, 0.0f, 10.0f)));
    TEST_CHECK_FALSE(context, fps_throwables_is_point_in_smoke(&world, vec3_create(30.0f, 0.0f, 30.0f)));

    Vec3 line_start = vec3_create(0.0f, 0.0f, 10.0f);
    Vec3 line_end = vec3_create(20.0f, 0.0f, 10.0f);
    TEST_CHECK_TRUE(context, fps_throwables_is_line_in_smoke(&world, line_start, line_end));
    TEST_CHECK_FALSE(context, fps_throwables_is_line_in_smoke(&world, vec3_create(0.0f, 0.0f, 30.0f), vec3_create(20.0f, 0.0f, 30.0f)));

    TEST_CHECK_RESULT(context, fps_throwables_spawn_smoke(NULL, smoke_center, 8.0f, 15.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(context, fps_throwables_is_point_in_smoke(NULL, smoke_center));
    TEST_CHECK_FALSE(context, fps_throwables_is_line_in_smoke(NULL, line_start, line_end));
}

void test_fps_throwables_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_THROWABLES_CASE, test_throwables},
        {TEST_THROWABLES_WEAPON_ROCK_CASE, test_throw_rock_and_weapon},
        {TEST_THROWABLES_SMOKE_CASE, test_smoke_grenade}
    };
    TestSuiteDesc suite = {TEST_THROWABLES_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
