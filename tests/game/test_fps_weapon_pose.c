#include "game/test_fps_weapon_pose.h"
#include <math.h>
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_weapon_pose.h"
#include "game/fps_viewmodel_anim.h"
#include "game/test_fps_weapon_pose_defs.h"
#include "math/quat.h"
#include "math/scalar_ops.h"

static void test_pose(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    FpsWeaponPoseRequest request = {&game->player, &game->weapons, FPS_F32_ZERO, FPS_F32_ZERO, quat_identity()};
    for (uint32_t slot = FPS_U32_ZERO; slot < FPS_WEAPON_COUNT; slot += FPS_U32_ONE) {
        game->weapons.active_slot = slot;
        FpsWeaponPose pose = {0};
        TEST_CHECK_OK(context, fps_weapon_pose_resolve(&request, &pose));
        Vec3 expected = mat4_transform_vec3(pose.model, game->weapons.settings.weapons[slot].muzzle_offset);
        TEST_CHECK_FLOAT_NEAR(context, vec3_length(vec3_sub(expected, pose.muzzle)), FPS_F32_ZERO, MATH_EPSILON_F32);
        game->player.position.x += FPS_F32_ONE;
        FpsWeaponPose translated = {0};
        TEST_CHECK_OK(context, fps_weapon_pose_resolve(&request, &translated));
        TEST_CHECK_FLOAT_NEAR(context, translated.muzzle.x - pose.muzzle.x, FPS_F32_ONE, MATH_EPSILON_F32);
    }
    FpsWeaponPose pose = {0};
    TEST_CHECK_RESULT(context, fps_weapon_pose_resolve(NULL, &pose), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_weapon_pose_resolve(&request, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    request.elapsed_seconds = NAN;
    TEST_CHECK_RESULT(context, fps_weapon_pose_resolve(&request, &pose), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_camera_authority(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->weapons.active_slot = FPS_WEAPON_AK47;
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    Quat q90 = quat_from_euler(FPS_F32_ZERO, math_deg_to_rad_f32(TEST_POSE_ANGLE_NINETY_DEG), FPS_F32_ZERO);
    FpsWeaponPoseRequest req_auth = {&game->player, &game->weapons, FPS_F32_ZERO, FPS_F32_ZERO, q90};
    FpsWeaponPose pose_auth1 = {0};
    TEST_CHECK_OK(context, fps_weapon_pose_resolve(&req_auth, &pose_auth1));
    game->player.yaw_degrees = TEST_POSE_ANGLE_ONE_EIGHTY_DEG;
    FpsWeaponPose pose_auth2 = {0};
    TEST_CHECK_OK(context, fps_weapon_pose_resolve(&req_auth, &pose_auth2));
    TEST_CHECK_FLOAT_NEAR(context, pose_auth1.muzzle.x, pose_auth2.muzzle.x, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, pose_auth1.muzzle.y, pose_auth2.muzzle.y, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(context, pose_auth1.muzzle.z, pose_auth2.muzzle.z, MATH_EPSILON_F32);
    FpsWeaponPoseRequest req_fallback = {&game->player, &game->weapons, FPS_F32_ZERO, FPS_F32_ZERO, quat_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO)};
    FpsWeaponPose pose_fallback = {0};
    TEST_CHECK_OK(context, fps_weapon_pose_resolve(&req_fallback, &pose_fallback));
    TEST_CHECK_TRUE(context, fabsf(pose_auth1.muzzle.x - pose_fallback.muzzle.x) > MATH_EPSILON_F32);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_grip_pivot(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    Quat camera = quat_from_euler(FPS_F32_HALF, FPS_F32_ONE, FPS_F32_HALF);
    FpsWeaponPoseRequest request = {&game->player, &game->weapons, FPS_F32_ZERO, FPS_F32_ZERO, camera};
    for (uint32_t slot = FPS_U32_ZERO; slot < FPS_WEAPON_COUNT; slot += FPS_U32_ONE) {
        game->weapons.active_slot = slot;
        const FpsViewmodelProfile *profile = &game->weapons.settings.presentation.weapons[slot];
        for (uint32_t state = FPS_VM_ANIM_STATE_IDLE; state <= FPS_VM_ANIM_STATE_RELOAD; state += FPS_U32_ONE) {
            TEST_CHECK_OK(context, fps_viewmodel_anim_play(&game->weapons.vm_anim, state, slot, FPS_F32_ONE));
            TEST_CHECK_OK(context, fps_viewmodel_anim_update(&game->weapons.vm_anim, FPS_F32_HALF));
            Vec3 offset = vec3_zero();
            Quat rotation = quat_identity();
            TEST_CHECK_OK(context, fps_viewmodel_anim_get_transform(&game->weapons.vm_anim, &offset, &rotation));
            FpsWeaponPose pose = {0};
            TEST_CHECK_OK(context, fps_weapon_pose_resolve(&request, &pose));
            Vec3 eye = game->player.position;
            eye.y += game->player.current_eye_height;
            Vec3 expected = vec3_add(eye, quat_rotate_vec3(camera, vec3_add(profile->offset, offset)));
            TEST_CHECK_FLOAT_NEAR(context, vec3_length(vec3_sub(pose.grip, expected)), FPS_F32_ZERO, MATH_EPSILON_F32);
            Vec3 hand = mat4_transform_vec3(pose.arms, profile->offset);
            TEST_CHECK_FLOAT_NEAR(context, vec3_length(vec3_sub(pose.grip, hand)), FPS_F32_ZERO, MATH_EPSILON_F32);
        }
    }
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

void test_fps_weapon_pose_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_POSE_CASE, test_pose},
        {TEST_POSE_CASE_CAMERA_AUTHORITY, test_camera_authority},
        {TEST_POSE_CASE_GRIP, test_grip_pivot}
    };
    TestSuiteDesc suite = {TEST_POSE_SUITE, cases, sizeof(cases) / sizeof(cases[FPS_U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
