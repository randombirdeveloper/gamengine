#include "game/test_fps_scene_entity_codec.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_scene_entity_codec.h"
#include "game/test_fps_scene_entity_codec_defs.h"

static void test_values(TestCaseContext *context)
{
    TEST_CHECK_U32_EQ(context, fps_scene_entity_resolve_role(FPS_JSON_STR_ROLE_GURNEY, strlen(FPS_JSON_STR_ROLE_GURNEY)), FPS_INTERACTABLE_ROLE_GURNEY);
    TEST_CHECK_U32_EQ(context, fps_scene_entity_resolve_profile(FPS_JSON_STR_PROF_FRIDGE, strlen(FPS_JSON_STR_PROF_FRIDGE)), FPS_INTERACT_PROFILE_MEDICAL_FRIDGE);
    TEST_CHECK_U32_EQ(context, fps_scene_entity_resolve_asset(FPS_JSON_STR_ASSET_TARGET, strlen(FPS_JSON_STR_ASSET_TARGET)), FPS_INTERACT_ASSET_TARGET);
    TEST_CHECK_U32_EQ(context, fps_scene_entity_resolve_socket(FPS_JSON_STR_SOCKET_GURNEY_EXIT_RIGHT, strlen(FPS_JSON_STR_SOCKET_GURNEY_EXIT_RIGHT)), FPS_INTERACT_SOCKET_GURNEY_EXIT_RIGHT);
}

static void test_defaults(TestCaseContext *context)
{
    Vec3 bounds = fps_scene_entity_default_bounds(FPS_INTERACTABLE_ROLE_GURNEY);
    TEST_CHECK_U32_EQ(context, fps_scene_entity_default_profile(FPS_INTERACTABLE_ROLE_GURNEY), FPS_INTERACT_PROFILE_HOSPITAL_GURNEY);
    TEST_CHECK_U32_EQ(context, fps_scene_entity_default_asset(FPS_INTERACTABLE_ROLE_GURNEY), FPS_INTERACT_ASSET_GURNEY);
    TEST_CHECK_FLOAT_NEAR(context, bounds.x, FPS_GURNEY_DEFAULT_DIM_X, TEST_FPS_SCENE_ENTITY_CODEC_EPSILON);
}

void test_fps_scene_entity_codec_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SCENE_ENTITY_CODEC_VALUES, test_values },
        { TEST_FPS_SCENE_ENTITY_CODEC_DEFAULTS, test_defaults }
    };
    TestSuiteDesc suite = { TEST_FPS_SCENE_ENTITY_CODEC_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST]) };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
