#include "game/test_fps_weapon_settings.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_weapon_settings.h"
#include "game/fps_game.h"
#include "game/fps_weapon_settings_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_weapon_settings_defs.h"

static void test_profiles(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsWeaponSettings settings = {0};
    TEST_CHECK_OK(context, fps_weapon_settings_load(context->allocator, &fixture.vfs, &settings));
    TEST_CHECK_U32_EQ(context, settings.weapons[FPS_WEAPON_SHOTGUN].pellet_count, FPS_SHOTGUN_PELLET_COUNT);
    TEST_CHECK_OK(context, fps_weapon_settings_validate(&settings));
    TEST_CHECK_RESULT(context, fps_weapon_settings_validate(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_weapon_settings_load(NULL, &fixture.vfs, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_weapon_settings_load(context->allocator, NULL, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_weapon_settings_load(context->allocator, &fixture.vfs, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsWeaponSettings original = settings;
    settings.weapons[FPS_WEAPON_GLOCK].range = NAN;
    TEST_CHECK_RESULT(context, fps_weapon_settings_validate(&settings), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    settings = original;
    const ByteSpan broken = {(const uint8_t *)TEST_FPS_SETTINGS_BROKEN, sizeof(TEST_FPS_SETTINGS_BROKEN) - SIZE_ONE};
    TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture.vfs, string_view_from_cstr(FPS_WEAPON_SETTINGS_URI), broken));
    TEST_CHECK_RESULT(context, fps_weapon_settings_load(context->allocator, &fixture.vfs, &settings), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_U32_EQ(context, settings.weapons[FPS_WEAPON_AK47].magazine_capacity, original.weapons[FPS_WEAPON_AK47].magazine_capacity);
    TEST_CHECK_RESULT(context, fps_game_create(context->allocator, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    test_fps_gpu_fixture_cleanup(&fixture);
}

static EngineResult load_oom(Allocator *allocator, void *user_data)
{
    TestFpsGpuFixture *fixture = user_data;
    FpsWeaponSettings settings = {0};
    return fps_weapon_settings_load(allocator, &fixture->vfs, &settings);
}

static void test_oom(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    fixture_memory_run_oom_sweep(context, load_oom, &fixture, TEST_FPS_SETTINGS_OOM_LIMIT);
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_weapon_settings_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_SETTINGS_CASE, test_profiles}, {TEST_FPS_SETTINGS_OOM, test_oom}};
    TestSuiteDesc suite = {TEST_FPS_SETTINGS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
