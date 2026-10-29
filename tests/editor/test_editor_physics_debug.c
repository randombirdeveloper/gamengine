#include "editor/test_editor_physics_debug.h"
#include <string.h>
#include "core/core_defs.h"
#include "editor/editor_physics_debug.h"
#include "editor/test_editor_physics_debug_defs.h"
#include "framework/test_assertions.h"

static void test_physics_debug_init_and_toggle(TestCaseContext *ctx)
{
    EditorPhysicsDebug dbg;
    EngineResult res = editor_physics_debug_init(&dbg);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, editor_physics_debug_is_enabled(&dbg));
    TEST_CHECK_TRUE(ctx, dbg.drawn_colliders_count == PHYSICS_DEBUG_ZERO_U32);

    res = editor_physics_debug_set_enabled(&dbg, false);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_FALSE(ctx, editor_physics_debug_is_enabled(&dbg));

    TEST_CHECK_TRUE(ctx, editor_physics_debug_get_body_color(BODY_DEBUG_STATIC) == PHYSICS_DEBUG_COLOR_STATIC);
    TEST_CHECK_TRUE(ctx, editor_physics_debug_get_body_color(BODY_DEBUG_TRIGGER) == PHYSICS_DEBUG_COLOR_TRIGGER);
    TEST_CHECK_TRUE(ctx, editor_physics_debug_get_body_color(BODY_DEBUG_DYNAMIC) == PHYSICS_DEBUG_COLOR_DYNAMIC);
}

static void test_physics_debug_draw_primitives(TestCaseContext *ctx)
{
    EditorPhysicsDebug dbg;
    TEST_CHECK_OK(ctx, editor_physics_debug_init(&dbg));

    uint32_t pixels[TEST_PHYSICS_FB_PIXELS] = {0};

    EngineResult res = editor_physics_debug_draw_line(
        pixels, TEST_PHYSICS_FB_W, TEST_PHYSICS_FB_H,
        TEST_BOX_MIN_X, TEST_BOX_MIN_Y, TEST_BOX_MAX_X, TEST_BOX_MAX_Y,
        PHYSICS_DEBUG_COLOR_RAY);
    TEST_CHECK_OK(ctx, res);

    res = editor_physics_debug_draw_box2d(
        &dbg, pixels, TEST_PHYSICS_FB_W, TEST_PHYSICS_FB_H,
        TEST_BOX_MIN_X, TEST_BOX_MIN_Y, TEST_BOX_MAX_X, TEST_BOX_MAX_Y,
        BODY_DEBUG_STATIC);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, dbg.drawn_colliders_count == PHYSICS_DEBUG_ONE_I32);

    res = editor_physics_debug_draw_circle2d(
        &dbg, pixels, TEST_PHYSICS_FB_W, TEST_PHYSICS_FB_H,
        TEST_CIRCLE_CX, TEST_CIRCLE_CY, TEST_CIRCLE_R,
        BODY_DEBUG_DYNAMIC);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, dbg.drawn_colliders_count == (PHYSICS_DEBUG_ONE_I32 + PHYSICS_DEBUG_ONE_I32));

    bool has_color = false;
    for (size_t i = PHYSICS_DEBUG_ZERO_SZ; i < TEST_PHYSICS_FB_PIXELS; i += PHYSICS_DEBUG_ONE_SZ) {
        if (pixels[i] != PHYSICS_DEBUG_ZERO_U32) {
            has_color = true;
            break;
        }
    }
    TEST_CHECK_TRUE(ctx, has_color);
}

static void test_physics_debug_invalid_arguments(TestCaseContext *ctx)
{
    EditorPhysicsDebug dbg;
    TEST_CHECK_OK(ctx, editor_physics_debug_init(&dbg));

    uint32_t pixels[TEST_PHYSICS_FB_PIXELS] = {0};

    TEST_CHECK_RESULT(ctx, editor_physics_debug_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_physics_debug_set_enabled(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_FALSE(ctx, editor_physics_debug_is_enabled(NULL));

    TEST_CHECK_RESULT(ctx, editor_physics_debug_draw_line(NULL, TEST_PHYSICS_FB_W, TEST_PHYSICS_FB_H, 0, 0, 1, 1, 0), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_physics_debug_draw_box2d(NULL, pixels, TEST_PHYSICS_FB_W, TEST_PHYSICS_FB_H, 0, 0, 1, 1, BODY_DEBUG_STATIC), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_physics_debug_draw_circle2d(NULL, pixels, TEST_PHYSICS_FB_W, TEST_PHYSICS_FB_H, 0, 0, 1, BODY_DEBUG_STATIC), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_physics_debug_draw_circle2d(&dbg, pixels, TEST_PHYSICS_FB_W, TEST_PHYSICS_FB_H, 0, 0, 0, BODY_DEBUG_STATIC), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, editor_physics_debug_set_enabled(&dbg, false));
    TEST_CHECK_RESULT(ctx, editor_physics_debug_draw_box2d(&dbg, pixels, TEST_PHYSICS_FB_W, TEST_PHYSICS_FB_H, 0, 0, 1, 1, BODY_DEBUG_STATIC), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc PHYSICS_DEBUG_TEST_CASES[] = {
    { TEST_CASE_PHYSICS_DEBUG_INIT, test_physics_debug_init_and_toggle },
    { TEST_CASE_PHYSICS_DEBUG_DRAW, test_physics_debug_draw_primitives },
    { TEST_CASE_PHYSICS_DEBUG_INVALID, test_physics_debug_invalid_arguments }
};

void test_editor_physics_debug_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_PHYSICS_DEBUG_SUITE_NAME;
    suite.cases = PHYSICS_DEBUG_TEST_CASES;
    suite.case_count = sizeof(PHYSICS_DEBUG_TEST_CASES) / sizeof(PHYSICS_DEBUG_TEST_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
