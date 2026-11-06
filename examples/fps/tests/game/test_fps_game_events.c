#include "game/test_fps_game_events.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game_events.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "platform/platform_defs.h"

static void test_events(TestCaseContext *context)
{
    FpsGameModule *module = NULL;
    GameModuleDesc desc = {0};
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, NULL, NULL, &module));
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_OK(context, desc.vtable.init(desc.user_data));
    FpsGame *game = fps_game_module_get_game(module);
    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_ESCAPE);
    TEST_CHECK_TRUE(context, game->is_paused);
    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_3);
    TEST_CHECK_U32_EQ(context, game->weapons.active_slot, FPS_WEAPON_AK47);
    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_R);
    TEST_CHECK_FALSE(context, game->is_paused);

    game->weapons.loadout[FPS_LOADOUT_SLOT_PRIMARY] = FPS_WEAPON_AK47;
    game->weapons.loadout[FPS_LOADOUT_SLOT_SECONDARY] = FPS_WEAPON_GLOCK;
    game->weapons.slots[FPS_WEAPON_AK47].is_unlocked = true;
    game->weapons.slots[FPS_WEAPON_GLOCK].is_unlocked = true;
    game->weapons.slots[FPS_WEAPON_KNIFE].is_unlocked = true;

    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_2);
    TEST_CHECK_OK(context, desc.vtable.update(module, FPS_MOD_FIXED_DT));
    TEST_CHECK_U32_EQ(context, game->weapons.active_slot, FPS_WEAPON_GLOCK);

    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_1);
    TEST_CHECK_OK(context, desc.vtable.update(module, FPS_MOD_FIXED_DT));
    TEST_CHECK_U32_EQ(context, game->weapons.active_slot, FPS_WEAPON_AK47);

    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_3);
    TEST_CHECK_OK(context, desc.vtable.update(module, FPS_MOD_FIXED_DT));
    TEST_CHECK_U32_EQ(context, game->weapons.active_slot, FPS_WEAPON_KNIFE);

    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_6);
    TEST_CHECK_OK(context, desc.vtable.update(module, FPS_MOD_FIXED_DT));
    TEST_CHECK_U32_EQ(context, game->weapons.active_slot, FPS_WEAPON_KNIFE);

    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_V);
    TEST_CHECK_U32_EQ(context, game->player.camera_mode, FPS_CAMERA_FIRST_PERSON);
    game->is_victory = true;
    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_R);
    TEST_CHECK_FALSE(context, game->is_victory);
    TEST_CHECK_RESULT(context, fps_game_module_play_audio(NULL, FPS_AUDIO_EVENT_EQUIP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
}

void test_fps_game_events_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_GPU_EVENTS_CASE, test_events}};
    TestSuiteDesc suite = {TEST_GPU_EVENTS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
