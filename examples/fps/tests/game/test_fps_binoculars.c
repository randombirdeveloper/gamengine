#include "game/test_fps_binoculars.h"
#include <string.h>
#include <math.h>
#include "fixtures/fixture_fps_game.h"
#include "game/fps_render_snapshot.h"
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
    TEST_CHECK_U32_EQ(ctx, fps_binoculars_get_mode(&b), FPS_BINOCULARS_MODE_GREEN_HOT);
    TEST_CHECK_OK(ctx, fps_binoculars_cycle_mode(&b));
    TEST_CHECK_U32_EQ(ctx, fps_binoculars_get_mode(&b), FPS_BINOCULARS_MODE_RED_HOT);
    TEST_CHECK_OK(ctx, fps_binoculars_cycle_mode(&b));
    TEST_CHECK_U32_EQ(ctx, fps_binoculars_get_mode(&b), FPS_BINOCULARS_MODE_IRON);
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


static void test_bino_gameplay(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    FpsGameInput input = {.switch_slot = game->weapons.active_slot, .binoculars_toggle = true, .fire = true};
    uint32_t ammunition = game->weapons.slots[game->weapons.active_slot].current_mag;
    TEST_CHECK_OK(context, fps_game_update(game, &input, FPS_BINOCULARS_EQUIP_DURATION, NULL));
    TEST_CHECK_U32_EQ(context, game->binoculars.state, FPS_BINOCULARS_STATE_ACTIVE);
    TEST_CHECK_U32_EQ(context, game->weapons.slots[game->weapons.active_slot].current_mag, ammunition);
    input.binoculars_toggle = false;
    input.binoculars_mode = true;
    input.zoom_cycle_edge = true;
    TEST_CHECK_OK(context, fps_game_update(game, &input, TEST_FPS_BINOCULARS_DELTA_T, NULL));
    TEST_CHECK_U32_EQ(context, game->binoculars.thermal_mode, FPS_BINOCULARS_MODE_BLACK_HOT);
    TEST_CHECK_FLOAT_NEAR(context, game->binoculars.zoom_factor, FPS_BINOCULARS_ZOOM_2X, TEST_FPS_BINOCULARS_EPSILON);
    FpsRenderSnapshot snapshot = CORE_ZERO_INIT;
    TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &snapshot));
    TEST_CHECK_U32_EQ(context, snapshot.binoculars.state, FPS_BINOCULARS_STATE_ACTIVE);
    input = (FpsGameInput){.switch_slot = game->weapons.active_slot, .binoculars_toggle = true};
    TEST_CHECK_OK(context, fps_game_update(game, &input, FPS_BINOCULARS_STOW_DURATION, NULL));
    TEST_CHECK_FALSE(context, fps_binoculars_is_active(&game->binoculars));
    TEST_CHECK_OK(context, fps_binoculars_toggle(&game->binoculars));
    TEST_CHECK_OK(context, fps_game_restart(game));
    TEST_CHECK_U32_EQ(context, game->binoculars.state, FPS_BINOCULARS_STATE_STOWED);
    TEST_CHECK_RESULT(context, fps_binoculars_step(NULL, &input, false, TEST_FPS_BINOCULARS_DELTA_T), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_binoculars_step(&game->binoculars, NULL, false, TEST_FPS_BINOCULARS_DELTA_T), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_binoculars_update(&game->binoculars, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_binoculars_toggle(&game->binoculars));
    input = (FpsGameInput)CORE_ZERO_INIT;
    TEST_CHECK_OK(context, fps_binoculars_step(&game->binoculars, &input, true, FPS_BINOCULARS_STOW_DURATION));
    TEST_CHECK_U32_EQ(context, game->binoculars.state, FPS_BINOCULARS_STATE_STOWED);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_binoculars_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_BINOCULARS_CASE_GAMEPLAY, test_bino_gameplay },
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
