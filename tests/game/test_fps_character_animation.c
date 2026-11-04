#include "game/test_fps_character_animation.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "game/fps_character_animation.h"
#include "game/test_fps_character_animation_defs.h"
#include "game/test_fps_gpu_fixture.h"
static void test_characters(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    FpsRenderMonster first = {0};
    first.is_active = true;
    first.animation.anim_state = FPS_MONSTER_ANIM_STATE_CHASE;
    first.animation.anim_time = FPS_F32_HALF;
    FpsRenderMonster second = first;
    second.animation.anim_state = FPS_MONSTER_ANIM_STATE_ATTACK;
    second.animation.anim_time = FPS_F32_HALF;
    bool visible = false;
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &first, U32_ZERO, &visible));
    TEST_CHECK_TRUE(context, visible);
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &second, U32_ONE, &visible));
    size_t bytes = (size_t)view->zombie_joint_count * sizeof(Mat4);
    TEST_CHECK_TRUE(context, memcmp(view->monster_palettes[U32_ZERO], view->monster_palettes[U32_ONE], bytes) != I32_ZERO);
    first.is_active = false;
    first.animation.anim_state = FPS_MONSTER_ANIM_STATE_DEATH;
    first.animation.anim_time = FPS_F32_HALF;
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &first, U32_ZERO, &visible));
    TEST_CHECK_TRUE(context, visible);
    const AssetSkeletalClip *clip = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_clip(view->animation, FPS_CLIP_NPC_DEATH, &clip));
    first.animation.anim_time = clip->duration_seconds;
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &first, U32_ZERO, &visible));
    TEST_CHECK_FALSE(context, visible);
    TEST_CHECK_RESULT(context, fps_character_animation_monster(view, &first, FPS_MONSTER_MAX_COUNT, &visible), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_character_animation_arms(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    test_fps_gpu_fixture_cleanup(&fixture);
}
void test_fps_character_animation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_CHARACTER_ANIMATION_CASE, test_characters}};
    TestSuiteDesc suite = {TEST_CHARACTER_ANIMATION_SUITE, cases, sizeof(cases) / sizeof(cases[U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
