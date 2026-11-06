#include "game/test_fps_binoculars.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_binoculars.h"
#include "game/test_fps_binoculars_defs.h"

static void test_bino_init(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_binoculars_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsBinoculars b = {0};
    TEST_CHECK_OK(ctx, fps_binoculars_init(&b));
    TEST_CHECK_U32_EQ(ctx, b.state, FPS_BINOCULARS_STATE_STOWED);
    TEST_CHECK_FALSE(ctx, fps_binoculars_is_active(&b));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_binoculars_get_zoom(&b), FPS_BINOCULARS_ZOOM_1X, TEST_FPS_BINOCULARS_EPSILON);
    TEST_CHECK_U32_EQ(ctx, fps_binoculars_get_mode(&b), FPS_BINOCULARS_MODE_WHITE_HOT);
}

static void test_bino_toggle(TestCaseContext *ctx)
{
    FpsBinoculars b = {0};
    TEST_CHECK_OK(ctx, fps_binoculars_init(&b));

    TEST_CHECK_OK(ctx, fps_binoculars_toggle(&b));
    TEST_CHECK_U32_EQ(ctx, b.state, FPS_BINOCULARS_STATE_EQUIPPING);

    for (uint32_t i = INDEX_FIRST; i < TEST_FPS_BINOCULARS_STEPS; ++i) {
        TEST_CHECK_OK(ctx, fps_binoculars_update(&b, TEST_FPS_BINOCULARS_DELTA_T));
    }
    TEST_CHECK_U32_EQ(ctx, b.state, FPS_BINOCULARS_STATE_ACTIVE);
    TEST_CHECK_TRUE(ctx, fps_binoculars_is_active(&b));

    TEST_CHECK_OK(ctx, fps_binoculars_toggle(&b));
    TEST_CHECK_U32_EQ(ctx, b.state, FPS_BINOCULARS_STATE_STOWING);

    for (uint32_t i = INDEX_FIRST; i < TEST_FPS_BINOCULARS_STEPS; ++i) {
        TEST_CHECK_OK(ctx, fps_binoculars_update(&b, TEST_FPS_BINOCULARS_DELTA_T));
    }
    TEST_CHECK_U32_EQ(ctx, b.state, FPS_BINOCULARS_STATE_STOWED);
    TEST_CHECK_FALSE(ctx, fps_binoculars_is_active(&b));
}

static void test_bino_zoom(TestCaseContext *ctx)
{
    FpsBinoculars b = {0};
    TEST_CHECK_OK(ctx, fps_binoculars_init(&b));

    TEST_CHECK_FLOAT_NEAR(ctx, fps_binoculars_get_zoom(&b), FPS_BINOCULARS_ZOOM_1X, TEST_FPS_BINOCULARS_EPSILON);
    TEST_CHECK_OK(ctx, fps_binoculars_cycle_zoom(&b));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_binoculars_get_zoom(&b), FPS_BINOCULARS_ZOOM_2X, TEST_FPS_BINOCULARS_EPSILON);
    TEST_CHECK_OK(ctx, fps_binoculars_cycle_zoom(&b));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_binoculars_get_zoom(&b), FPS_BINOCULARS_ZOOM_4X, TEST_FPS_BINOCULARS_EPSILON);
    TEST_CHECK_OK(ctx, fps_binoculars_cycle_zoom(&b));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_binoculars_get_zoom(&b), FPS_BINOCULARS_ZOOM_8X, TEST_FPS_BINOCULARS_EPSILON);
    TEST_CHECK_OK(ctx, fps_binoculars_cycle_zoom(&b));
    TEST_CHECK_FLOAT_NEAR(ctx, fps_binoculars_get_zoom(&b), FPS_BINOCULARS_ZOOM_1X, TEST_FPS_BINOCULARS_EPSILON);

    TEST_CHECK_U32_EQ(ctx, fps_binoculars_get_mode(&b), FPS_BINOCULARS_MODE_WHITE_HOT);
    TEST_CHECK_OK(ctx, fps_binoculars_cycle_mode(&b));
    TEST_CHECK_U32_EQ(ctx, fps_binoculars_get_mode(&b), FPS_BINOCULARS_MODE_BLACK_HOT);
    TEST_CHECK_OK(ctx, fps_binoculars_cycle_mode(&b));
    TEST_CHECK_U32_EQ(ctx, fps_binoculars_get_mode(&b), FPS_BINOCULARS_MODE_WHITE_HOT);
}

static void test_bino_update(TestCaseContext *ctx)
{
    FpsBinoculars b = {0};
    TEST_CHECK_OK(ctx, fps_binoculars_init(&b));
    b.state = FPS_BINOCULARS_STATE_ACTIVE;
    float bat_before = b.battery_level;

    TEST_CHECK_OK(ctx, fps_binoculars_update(&b, TEST_FPS_BINOCULARS_LONG_DELTA));
    TEST_CHECK_TRUE(ctx, b.battery_level < bat_before);

    TEST_CHECK_RESULT(ctx, fps_binoculars_update(NULL, TEST_FPS_BINOCULARS_ONE_SEC), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_binoculars_update(&b, TEST_FPS_BINOCULARS_NEG_DELTA), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_binoculars_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_BINOCULARS_CASE_INIT, test_bino_init },
        { TEST_FPS_BINOCULARS_CASE_TOGGLE, test_bino_toggle },
        { TEST_FPS_BINOCULARS_CASE_ZOOM, test_bino_zoom },
        { TEST_FPS_BINOCULARS_CASE_UPDATE, test_bino_update }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_BINOCULARS_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
