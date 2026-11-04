#include "game/test_fps_hand_interaction.h"
#include "game/test_fps_hand_interaction_defs.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_audio_defs.h"
#include "game/fps_hand_interaction.h"
#include "game/fps_hinged_object.h"
#include "game/fps_hospital_props.h"

static void test_fps_hand_interaction_rejects_invalid_args(TestCaseContext *context)
{
    FpsHandInteraction hand = {0};
    FpsPlayer player = {0};
    FpsHospital hospital = {0};
    bool accepted = false;
    TEST_CHECK_RESULT(context, fps_hand_interaction_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_hand_interaction_init(&hand));
    TEST_CHECK_RESULT(context, fps_hand_interaction_start_door(NULL, &player, &hospital, TEST_HAND_DOOR_0, &accepted),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hand_interaction_start_door(&hand, &player, &hospital, FPS_HOSPITAL_DOOR_COUNT, &accepted),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hand_interaction_start_prop(&hand, &player, &hospital, FPS_U32_ZERO, &accepted),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hand_interaction_step(NULL, &player, &hospital, true, false, false, TEST_HAND_DT_SMALL, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, -TEST_HAND_DT_SMALL, NULL),
        ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_fps_hand_interaction_selects_away_open_direction(TestCaseContext *context)
{
    Vec3 door_pos = vec3_create(FPS_F32_ZERO, FPS_ROOM_EXTENTS_Y, TEST_HAND_DOOR_0_Z);
    Vec3 player_south = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_HAND_PLAYER_NEAR_Z);
    Vec3 player_north = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_HAND_PLAYER_OTHER_Z);
    int32_t dir_from_south = fps_hand_interaction_select_open_direction(player_south, door_pos, FPS_F32_ZERO);
    int32_t dir_from_north = fps_hand_interaction_select_open_direction(player_north, door_pos, FPS_F32_ZERO);
    TEST_CHECK_I64_EQ(context, (int64_t)dir_from_south, (int64_t)FPS_HINGE_DIR_POSITIVE);
    TEST_CHECK_I64_EQ(context, (int64_t)dir_from_north, (int64_t)FPS_HINGE_DIR_NEGATIVE);

    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    FpsHandInteraction hand = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_player_init(&player, player_north));
    bool accepted = false;
    TEST_CHECK_OK(context, fps_hand_interaction_start_door(&hand, &player, &hospital, TEST_HAND_DOOR_0, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_FALSE(context, hospital.doors[TEST_HAND_DOOR_0].is_open);
    TEST_CHECK_I64_EQ(context, (int64_t)hospital.doors[TEST_HAND_DOOR_0].open_direction, (int64_t)FPS_HINGE_DIR_NEGATIVE);

    TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, FPS_HAND_DURATION_REACH + TEST_HAND_DT_SMALL, NULL));
    TEST_CHECK_TRUE(context, hand.grasp_latched);
    TEST_CHECK_FALSE(context, hand.leaf_motion_triggered);
    TEST_CHECK_FALSE(context, hospital.doors[TEST_HAND_DOOR_0].is_open);

    TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, FPS_HAND_DURATION_GRASP + TEST_HAND_DT_SMALL, NULL));
    TEST_CHECK_TRUE(context, hand.leaf_motion_triggered);
    TEST_CHECK_TRUE(context, hospital.doors[TEST_HAND_DOOR_0].is_open);
    TEST_CHECK_TRUE(context, hospital.doors[TEST_HAND_DOOR_0].target_angle_deg < FPS_F32_ZERO);

    int32_t dir_from_east = fps_hand_interaction_select_open_direction(
        vec3_create(FPS_F32_TWO, FPS_F32_ZERO, TEST_HAND_DOOR_0_Z), door_pos, FPS_DOOR_AXIS_RIGHT_ANGLE_DEG);
    int32_t dir_from_west = fps_hand_interaction_select_open_direction(
        vec3_create(-FPS_F32_TWO, FPS_F32_ZERO, TEST_HAND_DOOR_0_Z), door_pos, FPS_DOOR_AXIS_RIGHT_ANGLE_DEG);
    TEST_CHECK_I64_EQ(context, (int64_t)dir_from_east, (int64_t)FPS_HINGE_DIR_POSITIVE);
    TEST_CHECK_I64_EQ(context, (int64_t)dir_from_west, (int64_t)FPS_HINGE_DIR_NEGATIVE);
}

static void test_fps_hand_interaction_steps_door_grasp_swing_release(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    FpsHandInteraction hand = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_HAND_PLAYER_NEAR_Z)));
    bool accepted = false;
    TEST_CHECK_OK(context, fps_hand_interaction_start_door(&hand, &player, &hospital, TEST_HAND_DOOR_0, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_U64_EQ(context, (uint64_t)hand.phase, (uint64_t)FPS_HAND_PHASE_REACHING);
    TEST_CHECK_FALSE(context, hospital.doors[TEST_HAND_DOOR_0].is_open);
    Vec3 initial_handle = hand.handle_world_target;

    bool saw_grasp = false;
    bool saw_move = false;
    bool saw_release = false;
    bool saw_grasp_audio = false;
    bool saw_move_audio = false;
    bool saw_release_audio = false;
    for (uint32_t i = FPS_U32_ZERO; i < TEST_HAND_MAX_STEPS && hand.phase != FPS_HAND_PHASE_IDLE; i += FPS_U32_ONE) {
        TEST_CHECK_OK(context, fps_hinged_object_step_hospital(&hospital, TEST_HAND_DT_STEP, NULL, SIZE_ZERO));
        uint32_t ev = FPS_AUDIO_EVENT_NONE;
        TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, TEST_HAND_DT_STEP, &ev));
        if (hand.phase == FPS_HAND_PHASE_REACHING) {
            TEST_CHECK_FALSE(context, hospital.doors[TEST_HAND_DOOR_0].is_open);
            TEST_CHECK_TRUE(context, hand.weapon_lower_weight > FPS_F32_ZERO);
        }
        if (hand.phase == FPS_HAND_PHASE_GRASPING) {
            saw_grasp = true;
            TEST_CHECK_FALSE(context, hospital.doors[TEST_HAND_DOOR_0].is_open);
            TEST_CHECK_FLOAT_NEAR(context, hand.weapon_lower_weight, FPS_F32_ONE, TEST_HAND_EPSILON);
        }
        if (hand.phase == FPS_HAND_PHASE_MOVING_LEAF) {
            saw_move = true;
            TEST_CHECK_TRUE(context, hospital.doors[TEST_HAND_DOOR_0].is_open);
        }
        if (hand.phase == FPS_HAND_PHASE_RELEASING) { saw_release = true; }
        if (ev == FPS_AUDIO_EVENT_EQUIP) { saw_grasp_audio = true; }
        if (ev == FPS_AUDIO_EVENT_RELOAD) { saw_move_audio = true; }
        if (ev == FPS_AUDIO_EVENT_STEP_SNEAK) { saw_release_audio = true; }
    }
    TEST_CHECK_TRUE(context, saw_grasp);
    TEST_CHECK_TRUE(context, saw_move);
    TEST_CHECK_TRUE(context, saw_release);
    TEST_CHECK_TRUE(context, saw_grasp_audio);
    TEST_CHECK_TRUE(context, saw_move_audio);
    TEST_CHECK_TRUE(context, saw_release_audio);
    TEST_CHECK_U64_EQ(context, (uint64_t)hand.phase, (uint64_t)FPS_HAND_PHASE_IDLE);
    TEST_CHECK_FALSE(context, hand.has_active_target);
    TEST_CHECK_FLOAT_NEAR(context, hand.ik_weight, FPS_F32_ZERO, TEST_HAND_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, hand.weapon_lower_weight, FPS_F32_ZERO, TEST_HAND_EPSILON);

    FpsHingedObjectState open_st = {0};
    FpsHingedPose open_pose = {0};
    TEST_CHECK_OK(context, fps_hinged_object_from_door(&hospital.doors[TEST_HAND_DOOR_0], true, FPS_ROOM_EXTENTS_Y, &open_st));
    TEST_CHECK_OK(context, fps_hinged_object_compute_pose(&open_st, &open_pose));
    TEST_CHECK_TRUE(context, vec3_distance(initial_handle, open_pose.handle_world_position) > FPS_F32_ONE);
}

static void test_fps_hand_interaction_probes_locked_and_opens_unlocked(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    FpsHandInteraction hand = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(TEST_HAND_LOCKED_PLAYER_X, FPS_F32_ZERO, TEST_HAND_LOCKED_PLAYER_Z)));

    bool accepted = false;
    TEST_CHECK_OK(context, fps_hand_interaction_start_door(&hand, &player, &hospital, TEST_HAND_DOOR_LOCKED, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_TRUE(context, hand.is_locked_probe);
    TEST_CHECK_FALSE(context, hospital.doors[TEST_HAND_DOOR_LOCKED].is_open);

    bool saw_jiggle = false;
    for (uint32_t i = FPS_U32_ZERO; i < TEST_HAND_MAX_STEPS && hand.phase != FPS_HAND_PHASE_IDLE; i += FPS_U32_ONE) {
        uint32_t ev = FPS_AUDIO_EVENT_NONE;
        TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, TEST_HAND_DT_STEP, &ev));
        if (hand.phase == FPS_HAND_PHASE_LOCKED_JIGGLE) { saw_jiggle = true; }
    }
    TEST_CHECK_TRUE(context, saw_jiggle);
    TEST_CHECK_FALSE(context, hospital.doors[TEST_HAND_DOOR_LOCKED].is_open);

    hospital.doors[TEST_HAND_DOOR_LOCKED].is_locked = false;
    TEST_CHECK_OK(context, fps_hand_interaction_start_door(&hand, &player, &hospital, TEST_HAND_DOOR_LOCKED, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_FALSE(context, hand.is_locked_probe);
    TEST_CHECK_FALSE(context, hospital.doors[TEST_HAND_DOOR_LOCKED].is_open);

    TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, FPS_HAND_DURATION_REACH + FPS_HAND_DURATION_GRASP + TEST_HAND_DT_SMALL, NULL));
    TEST_CHECK_TRUE(context, hospital.doors[TEST_HAND_DOOR_LOCKED].is_open);
}

static void test_fps_hand_interaction_handles_occlusion_cancel_and_pause(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    FpsHandInteraction hand = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_HAND_PLAYER_FAR_Z)));

    bool accepted = false;
    TEST_CHECK_OK(context, fps_hand_interaction_start_door(&hand, &player, &hospital, TEST_HAND_DOOR_0, &accepted));
    TEST_CHECK_FALSE(context, accepted);

    player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_HAND_PLAYER_NEAR_Z);
    TEST_CHECK_OK(context, fps_hand_interaction_start_door(&hand, &player, &hospital, TEST_HAND_DOOR_0, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, true, false, TEST_HAND_DT_STEP, NULL));
    TEST_CHECK_FLOAT_NEAR(context, hand.phase_timer, FPS_F32_ZERO, TEST_HAND_EPSILON);

    TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, false, false, false, TEST_HAND_DT_SMALL, NULL));
    TEST_CHECK_U64_EQ(context, (uint64_t)hand.phase, (uint64_t)FPS_HAND_PHASE_RELEASING);

    TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, true, TEST_HAND_DT_SMALL, NULL));
    TEST_CHECK_U64_EQ(context, (uint64_t)hand.phase, (uint64_t)FPS_HAND_PHASE_IDLE);
    TEST_CHECK_FALSE(context, hand.has_active_target);
}

static void test_fps_hand_interaction_fridge_contact_and_open(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    FpsHandInteraction hand = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_HAND_FRIDGE_PLAYER_Z)));

    FpsHospitalPropInstance *fridge = &hospital.prop_instances[TEST_HAND_FRIDGE_INDEX];
    TEST_CHECK_OK(context, fps_hospital_prop_init_fridge(fridge, FPS_U32_ZERO, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_HAND_FRIDGE_POS_Z), FPS_F32_ZERO));
    hospital.prop_instance_count = FPS_U32_ONE;
    hospital.has_props = true;

    bool accepted = false;
    TEST_CHECK_OK(context, fps_hand_interaction_start_prop(&hand, &player, &hospital, TEST_HAND_FRIDGE_INDEX, &accepted));
    TEST_CHECK_TRUE(context, accepted);
    TEST_CHECK_FALSE(context, fridge->is_open);

    TEST_CHECK_OK(context, fps_hand_interaction_step(&hand, &player, &hospital, true, false, false, FPS_HAND_DURATION_REACH + FPS_HAND_DURATION_GRASP + TEST_HAND_DT_SMALL, NULL));
    TEST_CHECK_TRUE(context, fridge->is_open);
    TEST_CHECK_TRUE(context, fridge->is_moving);
}

static const TestCaseDesc HAND_CASES[] = {
    {TEST_FPS_HAND_CASE_INVALID, test_fps_hand_interaction_rejects_invalid_args},
    {TEST_FPS_HAND_CASE_DIRECTION, test_fps_hand_interaction_selects_away_open_direction},
    {TEST_FPS_HAND_CASE_SEQUENCE, test_fps_hand_interaction_steps_door_grasp_swing_release},
    {TEST_FPS_HAND_CASE_LOCKED, test_fps_hand_interaction_probes_locked_and_opens_unlocked},
    {TEST_FPS_HAND_CASE_CANCEL, test_fps_hand_interaction_handles_occlusion_cancel_and_pause},
    {TEST_FPS_HAND_CASE_FRIDGE, test_fps_hand_interaction_fridge_contact_and_open}
};

static const TestSuiteDesc HAND_SUITE = {
    TEST_FPS_HAND_SUITE_NAME,
    HAND_CASES,
    sizeof(HAND_CASES) / sizeof(HAND_CASES[INDEX_FIRST])
};

void test_fps_hand_interaction_register_suite(TestRunner *runner)
{
    engine_result_ignore(test_runner_register_suite(runner, &HAND_SUITE));
}
