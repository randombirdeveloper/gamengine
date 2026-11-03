#include "game/test_fps_weapon.h"
#include "fixtures/fixture_fps_game.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/fps_weapon.h"
#include "game/test_fps_weapon_defs.h"

static void test_fps_weapon_init_case(TestCaseContext *ctx)
{
    FpsWeaponInventory inv;
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&inv));
    TEST_CHECK_U32_EQ(ctx, inv.active_slot, FPS_WEAPON_AK47);
    TEST_CHECK_U32_EQ(ctx, inv.slots[FPS_WEAPON_AK47].current_mag, FPS_AK47_MAG_CAP);
    TEST_CHECK_U32_EQ(ctx, inv.slots[FPS_WEAPON_P90].current_mag, FPS_P90_MAG_CAP);
    TEST_CHECK_U32_EQ(ctx, inv.slots[FPS_WEAPON_GLOCK].current_mag, FPS_GLOCK_MAG_CAP);
}

static void test_fps_weapon_fire_case(TestCaseContext *ctx)
{
    FpsWeaponInventory inv;
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&inv));

    FpsWeaponFireRequest request = {TEST_FPS_WEAPON_DISTANCE, false};
    FpsWeaponFireResult result = {0};
    TEST_CHECK_OK(ctx, fps_weapon_fire(&inv, &request, &result));
    TEST_CHECK_U32_EQ(ctx, result.damage, FPS_AK47_DAMAGE);
    TEST_CHECK_U32_EQ(ctx, result.audio_event, FPS_AUDIO_EVENT_RIFLE_SHOT);
    TEST_CHECK_U32_EQ(ctx, inv.slots[FPS_WEAPON_AK47].current_mag, FPS_AK47_MAG_CAP - 1U);
}

static void test_fps_weapon_knife_case(TestCaseContext *ctx)
{
    FpsWeaponInventory inv;
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&inv));

    uint32_t sw_audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&inv, FPS_WEAPON_KNIFE, &sw_audio));
    TEST_CHECK_U32_EQ(ctx, inv.active_slot, FPS_WEAPON_KNIFE);

    FpsWeaponFireRequest request = {TEST_FPS_WEAPON_DISTANCE, false};
    FpsWeaponFireResult result = {0};

    request.target_distance = TEST_FPS_KNIFE_DISTANCE;
    TEST_CHECK_OK(ctx, fps_weapon_fire(&inv, &request, &result));
    TEST_CHECK_U32_EQ(ctx, result.damage, FPS_KNIFE_SLASH_DAMAGE);
    TEST_CHECK_FALSE(ctx, result.is_backstab);

    TEST_CHECK_OK(ctx, fps_weapon_update(&inv, 0.5f));
    request.is_behind_target = true;
    TEST_CHECK_OK(ctx, fps_weapon_fire(&inv, &request, &result));
    TEST_CHECK_U32_EQ(ctx, result.damage, FPS_KNIFE_BACKSTAB_DAMAGE);
    TEST_CHECK_TRUE(ctx, result.is_backstab);
}

static void test_fps_weapon_reload_case(TestCaseContext *ctx)
{
    FpsWeaponInventory inv;
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&inv));

    FpsWeaponFireRequest request = {TEST_FPS_WEAPON_DISTANCE, false};
    FpsWeaponFireResult result = {0};
    TEST_CHECK_OK(ctx, fps_weapon_fire(&inv, &request, &result));

    uint32_t rel_audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_reload(&inv, &rel_audio));
    TEST_CHECK_U32_EQ(ctx, rel_audio, FPS_AUDIO_EVENT_RELOAD);
    TEST_CHECK_TRUE(ctx, inv.slots[FPS_WEAPON_AK47].is_reloading);

    TEST_CHECK_OK(ctx, fps_weapon_update(&inv, 2.0f));
    TEST_CHECK_FALSE(ctx, inv.slots[FPS_WEAPON_AK47].is_reloading);
    TEST_CHECK_U32_EQ(ctx, inv.slots[FPS_WEAPON_AK47].current_mag, FPS_AK47_MAG_CAP);
}

static void test_fps_weapon_invalid_case(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fixture_fps_weapon_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_weapon_switch_slot(NULL, 0U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_weapon_fire(NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_weapon_reload(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_weapon_get_model_asset_path(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_fps_weapon_cases[] = {
    {TEST_CASE_FPS_WEAPON_INIT, test_fps_weapon_init_case},
    {TEST_CASE_FPS_WEAPON_FIRE, test_fps_weapon_fire_case},
    {TEST_CASE_FPS_WEAPON_KNIFE, test_fps_weapon_knife_case},
    {TEST_CASE_FPS_WEAPON_RELOAD, test_fps_weapon_reload_case},
    {TEST_CASE_FPS_WEAPON_INVALID, test_fps_weapon_invalid_case}
};

static const TestSuiteDesc k_fps_weapon_suite = {
    TEST_FPS_WEAPON_SUITE_NAME,
    k_fps_weapon_cases,
    sizeof(k_fps_weapon_cases) / sizeof(k_fps_weapon_cases[0])
};

void test_fps_weapon_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_weapon_suite);
}
