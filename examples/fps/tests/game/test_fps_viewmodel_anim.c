#include "game/test_fps_viewmodel_anim.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_viewmodel_anim.h"
#include "game/test_fps_viewmodel_anim_defs.h"
#include "math/math_defs.h"

static void test_vm_anim_lifecycle(TestCaseContext *ctx)
{
    FpsViewmodelAnimState anim = {0};
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_init(&anim));
    TEST_CHECK_U32_EQ(ctx, anim.state, FPS_VM_ANIM_STATE_IDLE);
    TEST_CHECK_FALSE(ctx, anim.is_playing);

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_play(&anim, FPS_VM_ANIM_STATE_SWING, FPS_WEAPON_KNIFE, MATH_ZERO_F32));
    TEST_CHECK_U32_EQ(ctx, anim.state, FPS_VM_ANIM_STATE_SWING);
    TEST_CHECK_TRUE(ctx, anim.is_playing);
    TEST_CHECK_FLOAT_NEAR(ctx, anim.duration, FPS_VM_SWING_DURATION_DEFAULT, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_cancel(&anim));
    TEST_CHECK_U32_EQ(ctx, anim.state, FPS_VM_ANIM_STATE_IDLE);
    TEST_CHECK_FALSE(ctx, anim.is_playing);
}

static void test_vm_anim_swing(TestCaseContext *ctx)
{
    FpsViewmodelAnimState anim = {0};
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_init(&anim));
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_play(&anim, FPS_VM_ANIM_STATE_SWING, FPS_WEAPON_KNIFE, FPS_VM_SWING_DURATION_DEFAULT));

    Vec3 offset = vec3_zero();
    Quat rot = quat_identity();

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_update(&anim, TEST_VM_ANIM_SWING_STEP_WINDUP));
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_get_transform(&anim, &offset, &rot));
    TEST_CHECK_TRUE(ctx, offset.x > MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, offset.z < MATH_ZERO_F32);

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_update(&anim, TEST_VM_ANIM_SWING_STEP_ACTIVE));
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_get_transform(&anim, &offset, &rot));
    TEST_CHECK_TRUE(ctx, offset.x < MATH_ZERO_F32);
    TEST_CHECK_TRUE(ctx, offset.z > MATH_ZERO_F32);

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_update(&anim, TEST_VM_ANIM_SWING_STEP_FINISH));
    TEST_CHECK_FALSE(ctx, anim.is_playing);
    TEST_CHECK_U32_EQ(ctx, anim.state, FPS_VM_ANIM_STATE_IDLE);
}

static void test_vm_anim_equip_and_reload(TestCaseContext *ctx)
{
    FpsViewmodelAnimState anim = {0};
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_init(&anim));

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_play(&anim, FPS_VM_ANIM_STATE_EQUIP, FPS_WEAPON_KNIFE, MATH_ZERO_F32));
    Vec3 offset = vec3_zero();
    Quat rot = quat_identity();
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_get_transform(&anim, &offset, &rot));
    TEST_CHECK_TRUE(ctx, offset.y < MATH_ZERO_F32);

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_update(&anim, FPS_VM_EQUIP_DURATION_DEFAULT));
    TEST_CHECK_FALSE(ctx, anim.is_playing);

    TEST_CHECK_OK(ctx, fps_viewmodel_anim_play(&anim, FPS_VM_ANIM_STATE_RELOAD, FPS_WEAPON_AK47, MATH_ZERO_F32));
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_update(&anim, TEST_VM_ANIM_RELOAD_MID));
    TEST_CHECK_OK(ctx, fps_viewmodel_anim_get_transform(&anim, &offset, &rot));
    TEST_CHECK_TRUE(ctx, offset.y < MATH_ZERO_F32);
}

static void test_invalid_argument_guards(TestCaseContext *ctx)
{
    FpsViewmodelAnimState anim = {0};
    Vec3 offset = vec3_zero();
    Quat rot = quat_identity();

    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_play(NULL, FPS_VM_ANIM_STATE_SWING, FPS_WEAPON_KNIFE, MATH_ZERO_F32), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_play(&anim, TEST_VM_ANIM_INVALID_STATE, FPS_WEAPON_KNIFE, MATH_ZERO_F32), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_play_trick(NULL, FPS_WEAPON_AK47, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_cancel(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_update(NULL, TEST_VM_ANIM_DT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_update(&anim, TEST_VM_ANIM_DT_INVALID), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_get_transform(NULL, &offset, &rot), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_get_transform(&anim, NULL, &rot), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_get_transform(&anim, &offset, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_viewmodel_anim_get_transforms(NULL, &offset, &rot, &offset, &rot), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_fire_pitch(TestCaseContext *context)
{
    FpsViewmodelAnimState anim = {0};
    TEST_CHECK_OK(context, fps_viewmodel_anim_play(&anim, FPS_VM_ANIM_STATE_FIRE, FPS_WEAPON_AK47, MATH_ZERO_F32));
    Vec3 offset = vec3_zero();
    Quat rotation = quat_identity();
    TEST_CHECK_OK(context, fps_viewmodel_anim_get_transform(&anim, &offset, &rotation));
    Vec3 barrel = quat_rotate_vec3(rotation, vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32));
    TEST_CHECK_TRUE(context, barrel.y > MATH_ZERO_F32);
    TEST_CHECK_TRUE(context, offset.z < MATH_ZERO_F32);
}

static void test_weapon_trick(TestCaseContext *context)
{
    FpsViewmodelAnimState anim = {0};
    Vec3 w_offset = vec3_zero();
    Quat w_rotation = quat_identity();
    Vec3 a_offset = vec3_zero();
    Quat a_rotation = quat_identity();
    TEST_CHECK_OK(context, fps_viewmodel_anim_play(&anim, FPS_VM_ANIM_STATE_TRICK,
        FPS_WEAPON_AK47, FPS_VM_TRICK_DURATION_DEFAULT));
    TEST_CHECK_OK(context, fps_viewmodel_anim_update(&anim, TEST_VM_ANIM_TRICK_STEP_LIFT));
    TEST_CHECK_OK(context, fps_viewmodel_anim_get_transforms(&anim, &w_offset, &w_rotation, &a_offset, &a_rotation));
    TEST_CHECK_TRUE(context, w_offset.y > MATH_ZERO_F32);
    TEST_CHECK_OK(context, fps_viewmodel_anim_update(&anim, TEST_VM_ANIM_TRICK_STEP_SPIN));
    TEST_CHECK_OK(context, fps_viewmodel_anim_get_transforms(&anim, &w_offset, &w_rotation, &a_offset, &a_rotation));
    TEST_CHECK_TRUE(context, fabsf(w_rotation.z) > MATH_ZERO_F32 || fabsf(w_rotation.w) < MATH_ONE_F32);
    TEST_CHECK_TRUE(context, fabsf(w_rotation.x) < TEST_VM_ANIM_EPSILON);
    TEST_CHECK_TRUE(context, fabsf(w_rotation.y) < TEST_VM_ANIM_EPSILON);
}

static void test_trick_zero_deviation(TestCaseContext *context)
{
    FpsViewmodelAnimState anim = {0};
    Vec3 w_offset = vec3_zero();
    Quat w_rotation = quat_identity();
    Vec3 a_offset = vec3_zero();
    Quat a_rotation = quat_identity();
    TEST_CHECK_OK(context, fps_viewmodel_anim_play(&anim, FPS_VM_ANIM_STATE_TRICK,
        FPS_WEAPON_AK47, FPS_VM_TRICK_DURATION_DEFAULT));
    TEST_CHECK_OK(context, fps_viewmodel_anim_update(&anim, FPS_VM_TRICK_DURATION_DEFAULT + TEST_VM_ANIM_EPSILON));
    TEST_CHECK_FALSE(context, anim.is_playing);
    TEST_CHECK_OK(context, fps_viewmodel_anim_get_transforms(&anim, &w_offset, &w_rotation, &a_offset, &a_rotation));
    TEST_CHECK_FLOAT_NEAR(context, w_offset.x, MATH_ZERO_F32, TEST_VM_ANIM_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, w_offset.y, MATH_ZERO_F32, TEST_VM_ANIM_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, w_offset.z, MATH_ZERO_F32, TEST_VM_ANIM_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, a_offset.x, MATH_ZERO_F32, TEST_VM_ANIM_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, a_offset.y, MATH_ZERO_F32, TEST_VM_ANIM_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, a_offset.z, MATH_ZERO_F32, TEST_VM_ANIM_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, w_rotation.w, MATH_ONE_F32, TEST_VM_ANIM_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, a_rotation.w, MATH_ONE_F32, TEST_VM_ANIM_EPSILON);
}

void test_fps_viewmodel_anim_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_VM_ANIM_CASE_LIFECYCLE, test_vm_anim_lifecycle},
        {TEST_VM_ANIM_CASE_SWING, test_vm_anim_swing},
        {TEST_VM_ANIM_CASE_EQUIP, test_vm_anim_equip_and_reload},
        {TEST_VM_ANIM_CASE_GUARDS, test_invalid_argument_guards},
        {TEST_VM_ANIM_CASE_FIRE, test_fire_pitch},
        {TEST_VM_ANIM_CASE_TRICK, test_weapon_trick},
        {TEST_VM_ANIM_CASE_ZERO_DEV, test_trick_zero_deviation}
    };
    TestSuiteDesc suite = {TEST_VM_ANIM_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
