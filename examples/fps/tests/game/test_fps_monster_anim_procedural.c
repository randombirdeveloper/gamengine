#include "game/test_fps_monster_anim_procedural.h"
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_defs.h"
#include "game/fps_monster_animation_defs.h"
#include "game/fps_monster_anim_procedural.h"
#include "game/test_fps_monster_anim_procedural_defs.h"
#include "math/vec3.h"

static void test_guards(TestCaseContext *ctx)
{
    Mat4 posture = mat4_identity();
    TEST_CHECK_RESULT(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_ZOMBIE, FPS_MONSTER_ANIM_STATE_IDLE, 0.0f, 1.0f, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_KIND_COUNT, FPS_MONSTER_ANIM_STATE_IDLE, 0.0f, 1.0f, &posture), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_ZOMBIE, FPS_MONSTER_ANIM_STATE_COUNT, 0.0f, 1.0f, &posture), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_ZOMBIE, FPS_MONSTER_ANIM_STATE_IDLE, -1.0f, 1.0f, &posture), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_ZOMBIE, FPS_MONSTER_ANIM_STATE_IDLE, 0.0f, 0.0f, &posture), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_death(TestCaseContext *ctx)
{
    for (uint32_t k = 0U; k < FPS_MONSTER_KIND_COUNT; ++k) {
        Mat4 posture = mat4_identity();
        TEST_CHECK_OK(ctx, fps_monster_anim_procedural_compute(
            k, FPS_MONSTER_ANIM_STATE_DEATH, TEST_PROC_TIME_HALF, TEST_PROC_DURATION, &posture));
        Vec3 up = vec3_create(0.0f, 1.0f, 0.0f);
        Vec3 rotated = mat4_transform_vec3(posture, up);
        TEST_CHECK_TRUE(ctx, rotated.y < up.y);
        TEST_CHECK_TRUE(ctx, rotated.z < up.z);
    }
}

static void test_walk(TestCaseContext *ctx)
{
    Mat4 posture = mat4_identity();
    TEST_CHECK_OK(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_GOLEM, FPS_MONSTER_ANIM_STATE_CHASE, 0.25f, TEST_PROC_DURATION, &posture));
    Vec3 origin = vec3_zero();
    Vec3 displaced = mat4_transform_vec3(posture, origin);
    TEST_CHECK_TRUE(ctx, displaced.y > 0.0f);

    Mat4 idle = mat4_identity();
    TEST_CHECK_OK(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_GOLEM, FPS_MONSTER_ANIM_STATE_IDLE, 0.25f, TEST_PROC_DURATION, &idle));
    Vec3 idle_pos = mat4_transform_vec3(idle, origin);
    TEST_CHECK_FLOAT_NEAR(ctx, idle_pos.y, 0.0f, 0.001f);
}

static void test_attack(TestCaseContext *ctx)
{
    Mat4 windup = mat4_identity();
    TEST_CHECK_OK(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_BRUTE, FPS_MONSTER_ANIM_STATE_ATTACK, TEST_PROC_TIME_WINDUP, TEST_PROC_DURATION, &windup));
    Vec3 p_windup = mat4_transform_vec3(windup, vec3_zero());
    TEST_CHECK_TRUE(ctx, p_windup.y > 0.0f);
    TEST_CHECK_TRUE(ctx, p_windup.z < 0.0f);

    Mat4 slam = mat4_identity();
    TEST_CHECK_OK(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_BRUTE, FPS_MONSTER_ANIM_STATE_ATTACK, TEST_PROC_TIME_SLAM, TEST_PROC_DURATION, &slam));
    Vec3 p_slam = mat4_transform_vec3(slam, vec3_zero());
    TEST_CHECK_TRUE(ctx, p_slam.y < 0.0f);
    TEST_CHECK_TRUE(ctx, p_slam.z > 0.0f);

    Mat4 zombie_slam = mat4_identity();
    TEST_CHECK_OK(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_ZOMBIE, FPS_MONSTER_ANIM_STATE_ATTACK, TEST_PROC_TIME_SLAM, TEST_PROC_DURATION, &zombie_slam));
    Vec3 pz_slam = mat4_transform_vec3(zombie_slam, vec3_zero());
    TEST_CHECK_TRUE(ctx, pz_slam.z > 0.0f);
}

static void test_hit(TestCaseContext *ctx)
{
    Mat4 hit = mat4_identity();
    TEST_CHECK_OK(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_MUTANT, FPS_MONSTER_ANIM_STATE_HIT, TEST_PROC_TIME_HALF, TEST_PROC_DURATION, &hit));
    Vec3 p_hit = mat4_transform_vec3(hit, vec3_zero());
    TEST_CHECK_TRUE(ctx, p_hit.z < 0.0f);

    Mat4 zombie_hit = mat4_identity();
    TEST_CHECK_OK(ctx, fps_monster_anim_procedural_compute(
        FPS_MONSTER_ZOMBIE, FPS_MONSTER_ANIM_STATE_HIT, TEST_PROC_TIME_HALF, TEST_PROC_DURATION, &zombie_hit));
    Vec3 pz_hit = mat4_transform_vec3(zombie_hit, vec3_zero());
    TEST_CHECK_TRUE(ctx, pz_hit.z < 0.0f);
}

void test_fps_monster_anim_procedural_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_CASE_PROC_INVALID, test_guards },
        { TEST_CASE_PROC_DEATH, test_death },
        { TEST_CASE_PROC_WALK, test_walk },
        { TEST_CASE_PROC_ATTACK, test_attack },
        { TEST_CASE_PROC_HIT, test_hit }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_MONSTER_ANIM_PROCEDURAL_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
