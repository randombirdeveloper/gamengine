#include "game/test_fps_weapon_pose.h"
#include <math.h>
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_weapon_pose.h"
#include "game/test_fps_weapon_pose_defs.h"
#include "math/scalar_ops.h"
static void test_pose(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    FpsWeaponPoseRequest request = {&game->player, &game->weapons, FPS_F32_ZERO, FPS_F32_ZERO};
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
void test_fps_weapon_pose_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_POSE_CASE, test_pose}};
    TestSuiteDesc suite = {TEST_POSE_SUITE, cases, sizeof(cases) / sizeof(cases[FPS_U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
