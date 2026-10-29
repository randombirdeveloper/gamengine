#include "renderer/passes_2d/test_sprite_animator.h"
#include <string.h>
#include "assets/loader_animation_clip.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "renderer/passes_2d/sprite_animator.h"
#include "renderer/passes_2d/test_sprite_animator_defs.h"

static void init_mock_anim_and_atlas(
    AssetAnimationClip *clip,
    AnimationFrame *frames,
    AssetSpriteAtlas *atlas,
    SpriteAtlasRegion *regions)
{
    for (uint32_t i = 0U; i < TEST_SA_FRAME_COUNT; ++i) {
        frames[i].atlas_region_index = i;
        frames[i].duration_seconds = TEST_SA_FRAME_DURATION;
        frames[i].has_event = (i == 1U);
        if (i == 1U) {
            memcpy(frames[i].event_tag, TEST_SA_EVENT_STEP, strlen(TEST_SA_EVENT_STEP) + 1U);
        }
        regions[i].u_min = (float)i * 0.25f;
        regions[i].v_min = 0.0f;
        regions[i].u_max = (float)(i + 1U) * 0.25f;
        regions[i].v_max = 1.0f;
    }
    clip->frame_count = TEST_SA_FRAME_COUNT;
    clip->total_duration_seconds = (float)TEST_SA_FRAME_COUNT * TEST_SA_FRAME_DURATION;
    clip->loops = true;
    clip->frames = frames;

    atlas->region_count = TEST_SA_FRAME_COUNT;
    atlas->regions = regions;
}

static void test_animator_playback_and_stepping(TestCaseContext *ctx)
{
    AssetAnimationClip clip = {0};
    AnimationFrame frames[TEST_SA_FRAME_COUNT];
    AssetSpriteAtlas atlas = {0};
    SpriteAtlasRegion regions[TEST_SA_FRAME_COUNT];
    init_mock_anim_and_atlas(&clip, frames, &atlas, regions);

    Sprite2DComponent sprite = {0};
    TEST_CHECK_OK(ctx, sprite_component_init(&sprite));

    SpriteAnimatorComponent anim = {0};
    TEST_CHECK_OK(ctx, sprite_animator_init(&anim));

    TEST_CHECK_OK(ctx, sprite_animator_play_clip(&anim, &clip, true));
    TEST_CHECK_TRUE(ctx, anim.is_playing);
    TEST_CHECK_FALSE(ctx, anim.is_paused);
    TEST_CHECK_U32_EQ(ctx, anim.current_frame, 0U);

    TEST_CHECK_OK(ctx, sprite_animator_step(&anim, 0.05f, &atlas, &sprite));
    TEST_CHECK_U32_EQ(ctx, anim.current_frame, 0U);

    TEST_CHECK_OK(ctx, sprite_animator_step(&anim, 0.06f, &atlas, &sprite));
    TEST_CHECK_U32_EQ(ctx, anim.current_frame, 1U);
    TEST_CHECK_FLOAT_NEAR(ctx, sprite.uv_min.x, 0.25f, MATH_EPSILON_F32);

    sprite_animator_pause(&anim);
    TEST_CHECK_TRUE(ctx, anim.is_paused);
    TEST_CHECK_OK(ctx, sprite_animator_step(&anim, 0.1f, &atlas, &sprite));
    TEST_CHECK_U32_EQ(ctx, anim.current_frame, 1U);

    sprite_animator_resume(&anim);
    TEST_CHECK_FALSE(ctx, anim.is_paused);
    TEST_CHECK_OK(ctx, sprite_animator_step(&anim, 0.1f, &atlas, &sprite));
    TEST_CHECK_U32_EQ(ctx, anim.current_frame, 2U);

    TEST_CHECK_OK(ctx, sprite_animator_step(&anim, 0.1f, &atlas, &sprite));
    TEST_CHECK_U32_EQ(ctx, anim.current_frame, 0U);
}

static void test_animator_states_and_events(TestCaseContext *ctx)
{
    AssetAnimationClip clip = {0};
    AnimationFrame frames[TEST_SA_FRAME_COUNT];
    AssetSpriteAtlas atlas = {0};
    SpriteAtlasRegion regions[TEST_SA_FRAME_COUNT];
    init_mock_anim_and_atlas(&clip, frames, &atlas, regions);

    Sprite2DComponent sprite = {0};
    TEST_CHECK_OK(ctx, sprite_component_init(&sprite));

    SpriteAnimatorComponent anim = {0};
    TEST_CHECK_OK(ctx, sprite_animator_init(&anim));

    StringView run_state = string_view_from_parts(TEST_SA_STATE_RUN, strlen(TEST_SA_STATE_RUN));
    TEST_CHECK_OK(ctx, sprite_animator_add_state(&anim, run_state, &clip, 1.0f));

    TEST_CHECK_OK(ctx, sprite_animator_transition_to(&anim, run_state, true));
    TEST_CHECK_FALSE(ctx, sprite_animator_has_events(&anim));

    TEST_CHECK_OK(ctx, sprite_animator_step(&anim, 0.11f, &atlas, &sprite));
    TEST_CHECK_TRUE(ctx, sprite_animator_has_events(&anim));

    SpriteAnimationEvent ev = {0};
    TEST_CHECK_OK(ctx, sprite_animator_pop_event(&anim, &ev));
    TEST_CHECK_CSTR_EQ(ctx, ev.event_tag, TEST_SA_EVENT_STEP);
    TEST_CHECK_U32_EQ(ctx, ev.frame_index, 1U);
    TEST_CHECK_FALSE(ctx, sprite_animator_has_events(&anim));

    sprite_animator_stop(&anim);
    TEST_CHECK_FALSE(ctx, anim.is_playing);
}

static const TestCaseDesc SPRITE_ANIM_CASES[] = {
    { TEST_SPRITE_ANIM_CASE_PLAYBACK, test_animator_playback_and_stepping },
    { TEST_SPRITE_ANIM_CASE_STATES, test_animator_states_and_events }
};

void test_sprite_animator_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_SPRITE_ANIM_SUITE,
        .cases = SPRITE_ANIM_CASES,
        .case_count = sizeof(SPRITE_ANIM_CASES) / sizeof(SPRITE_ANIM_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
