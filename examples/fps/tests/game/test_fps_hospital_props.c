#include "game/test_fps_hospital_props.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hand_interaction.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_props.h"
#include "game/fps_hud_texts_defs.h"
#include "game/fps_impact_pool.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_level_settings.h"
#include "game/fps_surface_query.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_hospital_props_defs.h"
#include "input/input_action_map.h"
#include "math/scalar_ops.h"
#include "platform/platform_defs.h"

static void test_props(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_level_settings_load(context->allocator, &fixture.vfs, &hospital));
    Mat4 model = {0};
    AABB3 bounds = {0};
    for (uint32_t kind = U32_ZERO; kind < FPS_HOSPITAL_PROP_KIND_COUNT; kind += U32_ONE) {
        TEST_CHECK_OK(context, fps_hospital_prop_geometry(&hospital, U32_ZERO, kind, &model, &bounds));
        Vec3 point = aabb3_center(bounds);
        point.y = FPS_F32_ZERO;
        Vec3 corrected = {0};
        TEST_CHECK_OK(context, fps_hospital_check_wall_collision(&hospital, point, FPS_F32_HALF, &corrected));
        TEST_CHECK_TRUE(context, vec3_length_sq(vec3_sub(point, corrected)) > MATH_EPSILON_F32);
        AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
        size_t count = SIZE_ZERO;
        TEST_CHECK_OK(context, fps_hospital_room_solids(&hospital, U32_ZERO, solids, &count));
        TEST_CHECK_TRUE(context, count <= FPS_HOSPITAL_SOLID_CAPACITY);
    }
    TEST_CHECK_RESULT(context, fps_hospital_prop_geometry(NULL, U32_ZERO, U32_ZERO, &model, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_prop_geometry(&hospital, FPS_HOSPITAL_ROOM_COUNT, U32_ZERO, &model, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_prop_geometry(&hospital, U32_ZERO, FPS_HOSPITAL_PROP_KIND_COUNT, &model, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    hospital.props[U32_ZERO].placement.w = NAN;
    TEST_CHECK_RESULT(context, fps_hospital_prop_geometry(&hospital, U32_ZERO, U32_ZERO, &model, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_prop_init_fridge(NULL, U32_ZERO, vec3_zero(), FPS_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hospital_prop_fridge_body_geometry(NULL, &model, &bounds, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    test_fps_gpu_fixture_cleanup(&fixture);
}

static void test_fridge_hand_open_and_tooltip(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    hospital.prop_instance_count = FPS_U32_ONE;
    TEST_CHECK_OK(context, fps_hospital_prop_init_fridge(
        &hospital.prop_instances[INDEX_FIRST], TEST_FRIDGE_ROOM_INDEX,
        vec3_create(TEST_FRIDGE_A_X, FPS_F32_ZERO, TEST_FRIDGE_A_Z), TEST_FRIDGE_YAW_ZERO));

    Ray3 front_ray = ray3_create(
        vec3_create(TEST_FRIDGE_A_X, TEST_FRIDGE_EYE_HEIGHT, TEST_FRIDGE_PLAYER_Z),
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE));
    FpsSurfaceHit closed_hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, front_ray, TEST_FRIDGE_RAY_DIST, &closed_hit));
    TEST_CHECK_TRUE(context, closed_hit.hit);
    TEST_CHECK_U32_EQ(context, closed_hit.surface.receiver.session, FPS_U32_ZERO);
    TEST_CHECK_U32_EQ(context, closed_hit.surface.model_kind, FPS_HOSPITAL_PROP_FRIDGE_DOOR);

    FpsPlayer player = {0};
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(TEST_FRIDGE_A_X, FPS_F32_ZERO, TEST_FRIDGE_PLAYER_Z)));
    player.yaw_degrees = TEST_FRIDGE_PLAYER_YAW;

    FpsInteractionFocusConfig fcfg = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_default_config(&fcfg));
    FpsInteractionFocus focus = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(
        &fcfg, &player, &hospital, NULL, FPS_U32_ZERO, false, FPS_U32_ZERO, NULL, TEST_FRIDGE_DT, &focus));
    TEST_CHECK_TRUE(context, focus.has_focus);
    TEST_CHECK_U32_EQ(context, (uint32_t)focus.target_kind, (uint32_t)FPS_FOCUS_TARGET_FRIDGE);
    TEST_CHECK_U32_EQ(context, focus.action_kind, FPS_INTERACT_ACTION_FRIDGE_OPEN);

    InputActionMap *map = NULL;
    TEST_CHECK_OK(context, input_action_map_create(context->allocator, &map));
    InputBinding bind_f = {INPUT_BINDING_KEY, U32_ZERO, PLATFORM_SCANCODE_F, FPS_F32_ONE};
    StringId act_id = U32_ZERO;
    TEST_CHECK_OK(context, input_action_map_bind_action(map, string_view_from_cstr(FPS_INTERACT_ACTION_NAME), &bind_f, &act_id));

    FpsInteractionTooltip tip = {0};
    TEST_CHECK_OK(context, fps_interaction_tooltip_format(&focus, map, NULL, &tip));
    TEST_CHECK_I64_EQ(context, (int64_t)strcmp(tip.key_label, TEST_FRIDGE_EXPECTED_KEY_F), (int64_t)I32_ZERO);
    TEST_CHECK_I64_EQ(context, (int64_t)strcmp(tip.action_label, FPS_LOCALE_KEY_ACT_FRIDGE_OPEN), (int64_t)I32_ZERO);

    FpsHandInteraction hand = {0};
    bool accepted = false;
    TEST_CHECK_OK(context, fps_hand_interaction_init(&hand));
    TEST_CHECK_OK(context, fps_hand_interaction_start_prop(&hand, &player, &hospital, FPS_U32_ZERO, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    for (uint32_t i = FPS_U32_ZERO; i < TEST_FRIDGE_STEPS; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, TEST_FRIDGE_DT, &ev));
        TEST_CHECK_OK(context, fps_hinged_object_step_hospital(&hospital, TEST_FRIDGE_DT, NULL, SIZE_ZERO));
    }
    TEST_CHECK_TRUE(context, hospital.prop_instances[INDEX_FIRST].is_open);
    TEST_CHECK_TRUE(context, hospital.prop_instances[INDEX_FIRST].current_angle_deg < -FPS_HINGE_DEFAULT_PASSABLE_DEG);

    FpsSurfaceHit open_hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, front_ray, TEST_FRIDGE_RAY_DIST, &open_hit));
    TEST_CHECK_TRUE(context, open_hit.hit);
    TEST_CHECK_U32_EQ(context, open_hit.surface.receiver.session, FPS_U32_ONE);
    TEST_CHECK_U32_EQ(context, open_hit.surface.model_kind, FPS_HOSPITAL_PROP_FRIDGE);
    TEST_CHECK_TRUE(context, open_hit.distance > closed_hit.distance);

    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(
        &fcfg, &player, &hospital, NULL, FPS_U32_ZERO, false, FPS_U32_ZERO, NULL, TEST_FRIDGE_DT, &focus));
    TEST_CHECK_TRUE(context, focus.has_focus);
    TEST_CHECK_U32_EQ(context, focus.action_kind, FPS_INTERACT_ACTION_FRIDGE_CLOSE);
    TEST_CHECK_OK(context, fps_interaction_tooltip_format(&focus, map, NULL, &tip));
    TEST_CHECK_I64_EQ(context, (int64_t)strcmp(tip.key_label, TEST_FRIDGE_EXPECTED_KEY_F), (int64_t)I32_ZERO);
    TEST_CHECK_I64_EQ(context, (int64_t)strcmp(tip.action_label, FPS_LOCALE_KEY_ACT_FRIDGE_CLOSE), (int64_t)I32_ZERO);
    TEST_CHECK_OK(context, input_action_map_destroy(map));
}

static void test_multi_fridge_obstruction_and_decal(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    hospital.prop_instance_count = FPS_U32_TWO;
    TEST_CHECK_OK(context, fps_hospital_prop_init_fridge(
        &hospital.prop_instances[INDEX_FIRST], TEST_FRIDGE_ROOM_INDEX,
        vec3_create(TEST_FRIDGE_A_X, FPS_F32_ZERO, TEST_FRIDGE_A_Z), TEST_FRIDGE_YAW_ZERO));
    TEST_CHECK_OK(context, fps_hospital_prop_init_fridge(
        &hospital.prop_instances[FPS_U32_ONE], TEST_FRIDGE_ROOM_INDEX,
        vec3_create(TEST_FRIDGE_B_X, FPS_F32_ZERO, TEST_FRIDGE_B_Z), TEST_FRIDGE_YAW_ZERO));

    Ray3 front_ray = ray3_create(
        vec3_create(TEST_FRIDGE_A_X, TEST_FRIDGE_EYE_HEIGHT, TEST_FRIDGE_PLAYER_Z),
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE));
    FpsSurfaceHit door_hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, front_ray, TEST_FRIDGE_RAY_DIST, &door_hit));
    TEST_CHECK_TRUE(context, door_hit.hit);
    TEST_CHECK_U32_EQ(context, door_hit.surface.receiver.session, FPS_U32_ZERO);

    FpsImpactPool decals = {0};
    TEST_CHECK_OK(context, fps_impact_pool_init(&decals, context->allocator, NULL));
    FpsFeedbackEvent impact = {0};
    impact.kind = FPS_FEEDBACK_IMPACT;
    impact.material = (uint32_t)FPS_MATERIAL_METAL;
    impact.position = door_hit.position;
    impact.normal = door_hit.normal;
    impact.target = door_hit.surface.receiver;
    TEST_CHECK_OK(context, fps_impact_pool_add(&decals, &impact, &hospital));
    Vec3 closed_decal_pos = decals.entries[INDEX_FIRST].world_position;

    FpsPlayer player = {0};
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(TEST_FRIDGE_A_X, FPS_F32_ZERO, TEST_FRIDGE_PLAYER_Z)));
    player.yaw_degrees = TEST_FRIDGE_PLAYER_YAW;
    FpsHandInteraction hand = {0};
    bool accepted = false;
    TEST_CHECK_OK(context, fps_hand_interaction_init(&hand));
    TEST_CHECK_OK(context, fps_hand_interaction_start_prop(&hand, &player, &hospital, FPS_U32_ZERO, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    for (uint32_t i = FPS_U32_ZERO; i < TEST_FRIDGE_STEPS; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, TEST_FRIDGE_DT, &ev));
        TEST_CHECK_OK(context, fps_hinged_object_step_hospital(&hospital, TEST_FRIDGE_DT, NULL, SIZE_ZERO));
    }
    TEST_CHECK_TRUE(context, hospital.prop_instances[INDEX_FIRST].is_open);
    TEST_CHECK_FALSE(context, hospital.prop_instances[FPS_U32_ONE].is_open);
    TEST_CHECK_TRUE(context, fabsf(hospital.prop_instances[FPS_U32_ONE].current_angle_deg) <= MATH_EPSILON_F32);

    TEST_CHECK_OK(context, fps_impact_pool_update(&decals, TEST_FRIDGE_DT, &hospital));
    Vec3 open_decal_pos = decals.entries[INDEX_FIRST].world_position;
    TEST_CHECK_TRUE(context, vec3_length(vec3_sub(open_decal_pos, closed_decal_pos)) > TEST_FRIDGE_DECAL_SHIFT_MIN);

    TEST_CHECK_OK(context, fps_hand_interaction_start_prop(&hand, &player, &hospital, FPS_U32_ZERO, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    FpsHingeObstacle obs = {vec3_create(TEST_FRIDGE_OBSTACLE_X, FPS_F32_ZERO, TEST_FRIDGE_OBSTACLE_Z), TEST_FRIDGE_OBSTACLE_RADIUS};
    for (uint32_t i = FPS_U32_ZERO; i < TEST_FRIDGE_STEPS; i += FPS_U32_ONE) {
        uint32_t ev = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, TEST_FRIDGE_DT, &ev));
        TEST_CHECK_OK(context, fps_hinged_object_step_hospital(&hospital, TEST_FRIDGE_DT, &obs, SIZE_ONE));
    }
    TEST_CHECK_TRUE(context, hospital.prop_instances[INDEX_FIRST].obstructed);
    TEST_CHECK_TRUE(context, fabsf(hospital.prop_instances[INDEX_FIRST].current_angle_deg) > FPS_F32_ONE);

    hospital.prop_instances[INDEX_FIRST].target_angle_deg = FPS_F32_ZERO;
    hospital.prop_instances[INDEX_FIRST].is_moving = true;
    hospital.prop_instances[INDEX_FIRST].is_open = false;
    for (uint32_t i = FPS_U32_ZERO; i < TEST_FRIDGE_STEPS; i += FPS_U32_ONE) {
        TEST_CHECK_OK(context, fps_hinged_object_step_hospital(&hospital, TEST_FRIDGE_DT, NULL, SIZE_ZERO));
    }
    TEST_CHECK_TRUE(context, fabsf(hospital.prop_instances[INDEX_FIRST].current_angle_deg) <= MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_impact_pool_update(&decals, TEST_FRIDGE_DT, &hospital));
    TEST_CHECK_TRUE(context, vec3_length(vec3_sub(decals.entries[INDEX_FIRST].world_position, closed_decal_pos)) < TEST_FRIDGE_DECAL_RETURN_EPS);
    TEST_CHECK_OK(context, fps_impact_pool_destroy(&decals));
}

static void test_breakable_reed_wall_blocks_and_breaks(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_hospital_spawn_default_reed_walls(&hospital));
    TEST_CHECK_U32_EQ(context, hospital.prop_instance_count, FPS_HOSPITAL_ROOM_COUNT);

    const FpsHospitalPropInstance *wall0 = &hospital.prop_instances[INDEX_FIRST];
    TEST_CHECK_TRUE(context, wall0->is_breakable);
    TEST_CHECK_FALSE(context, wall0->is_despawned);
    TEST_CHECK_U32_EQ(context, wall0->health, FPS_REED_WALL_DEFAULT_HEALTH);

    Ray3 ray = ray3_create(
        vec3_create(wall0->position.x, TEST_FRIDGE_EYE_HEIGHT, wall0->position.z - TEST_REED_BLAST_RADIUS),
        vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    FpsSurfaceHit hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, ray, TEST_FRIDGE_RAY_DIST, &hit));
    TEST_CHECK_TRUE(context, hit.hit);
    TEST_CHECK_U32_EQ(context, hit.surface.model_kind, FPS_HOSPITAL_PROP_REED_WALL);
    TEST_CHECK_U32_EQ(context, (uint32_t)hit.surface.material, (uint32_t)FPS_MATERIAL_WOOD);

    uint32_t nav_before = hospital.nav_revision;
    bool broken = false;
    TEST_CHECK_OK(context, fps_hospital_damage_prop(&hospital, FPS_U32_ZERO, TEST_REED_DAMAGE_PARTIAL, &broken));
    TEST_CHECK_FALSE(context, broken);
    TEST_CHECK_FALSE(context, wall0->is_despawned);

    TEST_CHECK_OK(context, fps_hospital_damage_prop(&hospital, FPS_U32_ZERO, TEST_REED_DAMAGE_LETHAL, &broken));
    TEST_CHECK_TRUE(context, broken);
    TEST_CHECK_TRUE(context, wall0->is_despawned);
    TEST_CHECK_U32_EQ(context, hospital.nav_revision, nav_before + FPS_U32_ONE);

    FpsSurfaceHit after_hit = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, ray, TEST_FRIDGE_RAY_DIST, &after_hit));
    TEST_CHECK_TRUE(context, !after_hit.hit || after_hit.surface.model_kind != FPS_HOSPITAL_PROP_REED_WALL);

    uint32_t broken_count = FPS_U32_ZERO;
    Vec3 wall1_pos = hospital.prop_instances[FPS_U32_ONE].position;
    TEST_CHECK_OK(context, fps_hospital_damage_props_in_radius(
        &hospital, wall1_pos, TEST_REED_BLAST_RADIUS, FPS_REED_WALL_DEFAULT_HEALTH, &broken_count));
    TEST_CHECK_U32_EQ(context, broken_count, FPS_U32_ONE);
    TEST_CHECK_TRUE(context, hospital.prop_instances[FPS_U32_ONE].is_despawned);

    TEST_CHECK_OK(context, fps_hospital_spawn_default_reed_walls(&hospital));
    TEST_CHECK_FALSE(context, hospital.prop_instances[INDEX_FIRST].is_despawned);
    TEST_CHECK_U32_EQ(context, hospital.prop_instances[INDEX_FIRST].health, FPS_REED_WALL_DEFAULT_HEALTH);
}

void test_fps_hospital_props_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_HOSPITAL_PROPS_CASE, test_props},
        {TEST_HOSPITAL_FRIDGE_OPEN_CASE, test_fridge_hand_open_and_tooltip},
        {TEST_HOSPITAL_FRIDGE_MULTI_DECAL_CASE, test_multi_fridge_obstruction_and_decal},
        {TEST_HOSPITAL_REED_WALL_CASE, test_breakable_reed_wall_blocks_and_breaks}
    };
    TestSuiteDesc suite = {TEST_HOSPITAL_PROPS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
