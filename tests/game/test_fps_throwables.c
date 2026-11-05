#include "game/test_fps_throwables.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital.h"
#include "game/fps_player.h"
#include "game/fps_throwables.h"
#include "game/test_fps_throwables_defs.h"

static FpsThrowableTuning tuning(void)
{
    return (FpsThrowableTuning){
        TEST_THROWABLE_GRAVITY, TEST_THROWABLE_DRAG, TEST_THROWABLE_BOUNCE, TEST_THROWABLE_FLOOR,
        TEST_THROWABLE_SPEED, TEST_THROWABLE_UP, TEST_THROWABLE_FUSE, TEST_THROWABLE_RADIUS,
        TEST_THROWABLE_FLASH_RADIUS, TEST_THROWABLE_FLASH_SECONDS, TEST_THROWABLE_SCALE,
        TEST_THROWABLE_DAMAGE, TEST_THROWABLE_COUNT, TEST_THROWABLE_COUNT
    };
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
    TEST_CHECK_RESULT(context, fps_throwables_init(NULL, &config), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_throwables_throw(&world, NULL, FPS_THROWABLE_KIND_GRENADE, &thrown), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_throwables_step(&world, &hospital, -TEST_THROWABLE_STEP, &batch), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_throwables_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_THROWABLES_CASE, test_throwables}};
    TestSuiteDesc suite = {TEST_THROWABLES_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
