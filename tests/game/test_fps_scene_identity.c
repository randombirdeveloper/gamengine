#include "game/test_fps_scene_identity.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_scene_identity.h"
#include "game/test_fps_scene_identity_defs.h"

static void test_exact_u32(TestCaseContext *context)
{
    TEST_CHECK_OK(context, fps_scene_identity_validate(TEST_FPS_SCENE_IDENTITY_VALID, strlen(TEST_FPS_SCENE_IDENTITY_VALID)));
}

static void test_duplicate_nested(TestCaseContext *context)
{
    TEST_CHECK_RESULT(context, fps_scene_identity_validate(TEST_FPS_SCENE_IDENTITY_DUP_ID, strlen(TEST_FPS_SCENE_IDENTITY_DUP_ID)), ENGINE_RESULT_ERR_ALREADY_EXISTS);
    TEST_CHECK_RESULT(context, fps_scene_identity_validate(TEST_FPS_SCENE_IDENTITY_DUP_PID, strlen(TEST_FPS_SCENE_IDENTITY_DUP_PID)), ENGINE_RESULT_ERR_ALREADY_EXISTS);
}

static void test_overflow(TestCaseContext *context)
{
    TEST_CHECK_RESULT(context, fps_scene_identity_validate(TEST_FPS_SCENE_IDENTITY_BAD_OVERFLOW, strlen(TEST_FPS_SCENE_IDENTITY_BAD_OVERFLOW)), ENGINE_RESULT_ERR_NUMERIC_OVERFLOW);
    TEST_CHECK_RESULT(context, fps_scene_identity_validate(NULL, strlen(TEST_FPS_SCENE_IDENTITY_VALID)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_scene_identity_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SCENE_IDENTITY_EXACT, test_exact_u32 },
        { TEST_FPS_SCENE_IDENTITY_DUPLICATE, test_duplicate_nested },
        { TEST_FPS_SCENE_IDENTITY_OVERFLOW, test_overflow }
    };
    TestSuiteDesc suite = { TEST_FPS_SCENE_IDENTITY_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST]) };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
