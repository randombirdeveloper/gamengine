#include "game/test_fps_animation_presentation.h"
#include <math.h>
#include <string.h>
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_animation_presentation.h"
#include "game/fps_animation_presentation_defs.h"
#include "game/fps_defs.h"
#include "game/test_fps_animation_presentation_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "renderer/passes_3d/skinned_mesh_pass_defs.h"
static void test_sample(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsAnimationPresentation *presentation = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_create(context->allocator, &fixture.vfs, &presentation));
    FpsMonsterAnimationTiming timing = {0};
    TEST_CHECK_OK(context, fps_animation_presentation_timing(presentation, &timing));
    TEST_CHECK_TRUE(context, timing.attack_marker < timing.attack_duration);
    TEST_CHECK_RESULT(context, fps_animation_presentation_timing(NULL, &timing), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_animation_presentation_timing(presentation, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    Mat4 posture = {0};
    TEST_CHECK_OK(context, fps_animation_presentation_crawler_pose(presentation, FPS_F32_ZERO, &posture));
    TEST_CHECK_FLOAT_NEAR(context, posture.m[MAT4_IDX_5], FPS_F32_ONE, MATH_EPSILON_F32);
    TEST_CHECK_RESULT(context, fps_animation_presentation_crawler_pose(NULL, FPS_F32_ONE, &posture), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_animation_presentation_crawler_pose(presentation, NAN, &posture), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsAnimationSample first = {FPS_CLIP_NPC_CHASE, FPS_CLIP_NPC_IDLE, FPS_F32_HALF, FPS_F32_ZERO, true};
    const SkeletonPose *pose = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_sample(presentation, &first, &pose));
    Mat4 saved[SKINNED_MESH_MAX_JOINTS] = {0};
    memcpy(saved, pose->palette_matrices, (size_t)pose->joint_count * sizeof(Mat4));
    FpsAnimationSample second = {FPS_CLIP_NPC_ATTACK, FPS_CLIP_NPC_CHASE, FPS_F32_HALF, FPS_F32_HALF, false};
    TEST_CHECK_OK(context, fps_animation_presentation_sample(presentation, &second, &pose));
    TEST_CHECK_TRUE(context, memcmp(saved, pose->palette_matrices, (size_t)pose->joint_count * sizeof(Mat4)) != FPS_I32_ZERO);
    TEST_CHECK_OK(context, fps_animation_presentation_sample(presentation, &first, &pose));
    TEST_CHECK_TRUE(context, memcmp(saved, pose->palette_matrices, (size_t)pose->joint_count * sizeof(Mat4)) == FPS_I32_ZERO);
    first.time_seconds = NAN;
    TEST_CHECK_RESULT(context, fps_animation_presentation_sample(presentation, &first, &pose), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_animation_presentation_sample(NULL, &second, &pose), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    const AssetSkeletalClip *clip = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_clip(presentation, FPS_CLIP_NPC_DEATH, &clip));
    TEST_CHECK_TRUE(context, clip->duration_seconds > FPS_F32_ZERO);
    TEST_CHECK_RESULT(context, fps_animation_presentation_clip(presentation, FPS_CLIP_COUNT, &clip), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_animation_presentation_destroy(presentation));
    test_fps_gpu_fixture_cleanup(&fixture);
}
static EngineResult create_oom(Allocator *allocator, void *user_data)
{
    TestFpsGpuFixture *fixture = user_data;
    FpsAnimationPresentation *presentation = NULL;
    EngineResult status = fps_animation_presentation_create(allocator, &fixture->vfs, &presentation);
    if (presentation != NULL) { engine_result_ignore(fps_animation_presentation_destroy(presentation)); }
    return status;
}
static void test_oom(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    fixture_memory_run_oom_sweep(context, create_oom, &fixture, TEST_ANIMATION_PRESENTATION_OOM_LIMIT);
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_settings(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    static const char *const configs[] = {TEST_ANIMATION_SETTINGS_MISSING, TEST_ANIMATION_SETTINGS_INVALID};
    for (size_t index = INDEX_FIRST; index < sizeof(configs) / sizeof(configs[INDEX_FIRST]); index += INDEX_STEP) {
        TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture.vfs, string_view_from_cstr(FPS_ANIMATION_SETTINGS_URI),
            byte_span_from_string_view(string_view_from_cstr(configs[index]))));
        FpsAnimationPresentation *presentation = NULL;
        TEST_CHECK_RESULT(context, fps_animation_presentation_create(context->allocator, &fixture.vfs, &presentation), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
        TEST_CHECK_TRUE(context, presentation == NULL);
    }
    test_fps_gpu_fixture_cleanup(&fixture);
}
void test_fps_animation_presentation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_ANIMATION_PRESENTATION_CASE, test_sample}, {TEST_ANIMATION_PRESENTATION_OOM, test_oom},
        {TEST_ANIMATION_PRESENTATION_SETTINGS, test_settings}};
    TestSuiteDesc suite = {TEST_ANIMATION_PRESENTATION_SUITE, cases, sizeof(cases) / sizeof(cases[FPS_U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
