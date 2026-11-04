#include "game/test_fps_weapon.h"
#include "fixtures/fixture_fps_game.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/fps_weapon.h"
#include "game/test_fps_weapon_defs.h"
#include "core/core_defs.h"

static void test_reload_ledger_atomic(TestCaseContext *ctx)
{
    FpsWeaponInventory inv = {0};
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&inv));
    FpsWeaponSlot *slot = &inv.slots[FPS_WEAPON_AK47];
    slot->current_mag = TEST_FPS_RELOAD_HALF_MAG;
    slot->reserve_ammo = UINT32_MAX;
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_reload(&inv, &audio));
    FpsReloadState before = slot->reload;
    TEST_CHECK_RESULT(ctx, fps_weapon_update(&inv, TEST_FPS_RELOAD_OVERFLOW_STEP), ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_U32_EQ(ctx, slot->current_mag, TEST_FPS_RELOAD_HALF_MAG);
    TEST_CHECK_U32_EQ(ctx, slot->reserve_ammo, UINT32_MAX);
    TEST_CHECK_U32_EQ(ctx, slot->reload.stage, before.stage);
    TEST_CHECK_TRUE(ctx, slot->reload.timer == before.timer);
    TEST_CHECK_TRUE(ctx, slot->reload.has_magazine);
}

static void test_reload_seat_commit(TestCaseContext *ctx)
{
    FpsWeaponInventory inv = {0};
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&inv));
    FpsWeaponSlot *slot = &inv.slots[FPS_WEAPON_AK47];
    slot->current_mag = TEST_FPS_RELOAD_HALF_MAG;
    uint32_t total = slot->current_mag + slot->reserve_ammo;
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_reload(&inv, &audio));
    TEST_CHECK_OK(ctx, fps_weapon_update(&inv, TEST_FPS_RELOAD_BEFORE_SEAT));
    TEST_CHECK_U32_EQ(ctx, slot->reload.stage, FPS_RELOAD_STAGE_SEAT);
    TEST_CHECK_U32_EQ(ctx, inv.vm_anim.state, FPS_VM_ANIM_STATE_RELOAD);
    TEST_CHECK_TRUE(ctx, inv.vm_anim.anim_time == slot->reload.elapsed);
    TEST_CHECK_TRUE(ctx, inv.vm_anim.duration == slot->reload.timeline.duration);
    TEST_CHECK_FALSE(ctx, slot->reload.has_magazine);
    TEST_CHECK_U32_EQ(ctx, slot->current_mag, U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, slot->reserve_ammo, total);
    TEST_CHECK_OK(ctx, fps_weapon_cancel_attacks(&inv));
    FpsWeaponFireRequest request = {TEST_FPS_WEAPON_DISTANCE, false};
    FpsWeaponFireResult fired = {0};
    TEST_CHECK_OK(ctx, fps_weapon_fire(&inv, &request, &fired));
    TEST_CHECK_FALSE(ctx, fired.fired);
    TEST_CHECK_OK(ctx, fps_weapon_reload(&inv, &audio));
    TEST_CHECK_OK(ctx, fps_weapon_update(&inv, TEST_FPS_RELOAD_BEFORE_SEAT));
    TEST_CHECK_FALSE(ctx, slot->reload.has_magazine);
    TEST_CHECK_OK(ctx, fps_weapon_update(&inv, TEST_FPS_RELOAD_SEAT_STEP));
    TEST_CHECK_TRUE(ctx, slot->reload.has_magazine);
    TEST_CHECK_U32_EQ(ctx, slot->current_mag + slot->reserve_ammo, total);
    uint32_t mag = slot->current_mag;
    uint32_t reserve = slot->reserve_ammo;
    TEST_CHECK_OK(ctx, fps_weapon_update(&inv, TEST_FPS_RELOAD_SEAT_STEP));
    TEST_CHECK_U32_EQ(ctx, slot->current_mag, mag);
    TEST_CHECK_U32_EQ(ctx, slot->reserve_ammo, reserve);
}

static void test_reload_duplicate_start(TestCaseContext *ctx)
{
    FpsWeaponInventory inv = {0};
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&inv));
    FpsWeaponSlot *slot = &inv.slots[FPS_WEAPON_AK47];
    slot->current_mag = TEST_FPS_RELOAD_HALF_MAG;
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_reload(&inv, &audio));
    TEST_CHECK_OK(ctx, fps_weapon_update(&inv, TEST_FPS_RELOAD_OVERFLOW_STEP));
    FpsReloadState before = slot->reload;
    TEST_CHECK_OK(ctx, fps_reload_state_start(&slot->reload, FPS_WEAPON_AK47, slot->current_mag,
        inv.settings.weapons[FPS_WEAPON_AK47].magazine_capacity, slot->reserve_ammo, &audio));
    TEST_CHECK_U32_EQ(ctx, audio, FPS_AUDIO_EVENT_NONE);
    TEST_CHECK_U32_EQ(ctx, slot->reload.stage, before.stage);
    TEST_CHECK_TRUE(ctx, slot->reload.timer == before.timer);
    TEST_CHECK_FALSE(ctx, slot->reload.has_magazine);
}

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

static void test_fps_weapon_update_events_case(TestCaseContext *ctx)
{
    FpsWeaponInventory inv = {0};
    TEST_CHECK_OK(ctx, fixture_fps_weapon_init(&inv));
    FpsWeaponSlot *slot = &inv.slots[FPS_WEAPON_AK47];
    slot->current_mag = TEST_FPS_RELOAD_HALF_MAG;

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_reload(&inv, &audio));
    TEST_CHECK_U32_EQ(ctx, audio, FPS_AUDIO_EVENT_RELOAD);

    FpsReloadEventBatch batch = {0};
    TEST_CHECK_OK(ctx, fps_weapon_update_events(&inv, TEST_FPS_RELOAD_BEFORE_SEAT, &batch));
    TEST_CHECK_TRUE(ctx, batch.count > U32_ZERO);
    bool found_drop = false;
    bool found_audio = false;
    for (uint32_t i = U32_ZERO; i < batch.count; i += U32_ONE) {
        if (batch.events[i].spawn_dropped_mag) { found_drop = true; }
        if (batch.events[i].audio_event == FPS_AUDIO_EVENT_RELOAD) { found_audio = true; }
    }
    TEST_CHECK_TRUE(ctx, found_drop);
    TEST_CHECK_TRUE(ctx, found_audio);

    TEST_CHECK_RESULT(ctx, fps_weapon_update_events(NULL, 0.1f, &batch), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_weapon_update_events(&inv, 0.1f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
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
    {TEST_CASE_FPS_WEAPON_RELOAD_LEDGER, test_reload_ledger_atomic},
    {TEST_CASE_FPS_WEAPON_RELOAD_SEAT, test_reload_seat_commit},
    {TEST_CASE_FPS_WEAPON_RELOAD_RESTART, test_reload_duplicate_start},
    {TEST_CASE_FPS_WEAPON_UPDATE_EVENTS, test_fps_weapon_update_events_case},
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
