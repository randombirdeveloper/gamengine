#include "game/test_fps_scene_json.h"
#include <string.h>
#include "core/core_defs.h"
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "game/fps_scene_bindings.h"
#include "game/test_fps_scene_json_defs.h"

static void test_json_load_and_editor_roundtrip(TestCaseContext *context)
{
    EcsWorld ecs = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs, context->allocator, TEST_JSON_ECS_CAPACITY));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs, NULL, &types));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));

    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_LEGACY_SCENE, strlen(TEST_JSON_LEGACY_SCENE)));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs, &types, &hospital));
    TEST_CHECK_TRUE(context, hospital.doors[FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE].is_locked);

    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_EDITOR_SCENE, strlen(TEST_JSON_EDITOR_SCENE)));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs, &types, &hospital));
    TEST_CHECK_FLOAT_NEAR(context, hospital.doors[FPS_U32_ZERO].position.x, TEST_JSON_DOOR0_X, TEST_JSON_EPSILON);
    TEST_CHECK_U32_EQ(context, hospital.prop_instance_count, TEST_JSON_EXPECTED_PROPS);

    uint32_t gurney_count = FPS_U32_ZERO;
    uint32_t fridge_count = FPS_U32_ZERO;
    for (uint32_t i = FPS_U32_ZERO; i < hospital.prop_instance_count; i += FPS_U32_ONE) {
        if (hospital.prop_instances[i].role_id == FPS_INTERACTABLE_ROLE_GURNEY) { gurney_count += FPS_U32_ONE; }
        if (hospital.prop_instances[i].role_id == FPS_INTERACTABLE_ROLE_FRIDGE) { fridge_count += FPS_U32_ONE; }
    }
    TEST_CHECK_U32_EQ(context, gurney_count, FPS_U32_TWO);
    TEST_CHECK_U32_EQ(context, fridge_count, FPS_U32_TWO);
    ecs_world_cleanup(&ecs);
}

static void test_json_errors(TestCaseContext *context)
{
    EcsWorld ecs = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs, context->allocator, TEST_JSON_ECS_CAPACITY));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs, NULL, &types));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));

    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(NULL, &types, &hospital, TEST_JSON_EDITOR_SCENE, strlen(TEST_JSON_EDITOR_SCENE)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_BAD_PROFILE, strlen(TEST_JSON_BAD_PROFILE)), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_BAD_ROLE, strlen(TEST_JSON_BAD_ROLE)), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_BAD_ASSET, strlen(TEST_JSON_BAD_ASSET)), ENGINE_RESULT_ERR_NOT_FOUND);
    ecs_world_cleanup(&ecs);
}

void test_fps_scene_json_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SCENE_JSON_CASE_LOAD, test_json_load_and_editor_roundtrip },
        { TEST_FPS_SCENE_JSON_CASE_ERRORS, test_json_errors }
    };
    TestSuiteDesc suite = { TEST_FPS_SCENE_JSON_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST]) };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
