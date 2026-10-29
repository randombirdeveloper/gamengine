#include "assets/test_loader_animation_clip.h"
#include <string.h>
#include "assets/loader_animation_clip.h"
#include "assets/test_loader_animation_clip_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_anim_clip_load_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    uint8_t buffer[TEST_ANIM_BUFFER_CAP];
    memset(buffer, (int)ANIM_INDEX_ZERO, sizeof(buffer));

    uint32_t magic = ANIM_HEADER_MAGIC;
    uint32_t version = ANIM_VERSION_1;
    uint32_t name_len = (uint32_t)strlen(TEST_ANIM_CLIP_NAME);
    uint32_t frame_count = TEST_ANIM_FRAME_COUNT;
    uint32_t loops = 1U;

    memcpy(&buffer[ANIM_OFFSET_MAGIC], &magic, sizeof(uint32_t));
    memcpy(&buffer[ANIM_OFFSET_VERSION], &version, sizeof(uint32_t));
    memcpy(&buffer[ANIM_OFFSET_NAME_LEN], &name_len, sizeof(uint32_t));
    memcpy(&buffer[ANIM_OFFSET_NAME], TEST_ANIM_CLIP_NAME, (size_t)name_len);
    memcpy(&buffer[ANIM_OFFSET_FRAME_COUNT], &frame_count, sizeof(uint32_t));
    memcpy(&buffer[ANIM_OFFSET_LOOPS], &loops, sizeof(uint32_t));

    for (uint32_t i = 0U; i < frame_count; ++i) {
        uint8_t *fp = &buffer[ANIM_HEADER_SIZE + (i * ANIM_FRAME_RECORD_SIZE)];
        uint32_t region_idx = i;
        float dur = TEST_ANIM_FRAME_DURATION;
        uint32_t ev_len = (i == 1U) ? (uint32_t)strlen(TEST_ANIM_EVENT_TAG) : 0U;
        memcpy(&fp[ANIM_FRAME_OFFSET_REGION], &region_idx, sizeof(uint32_t));
        memcpy(&fp[ANIM_FRAME_OFFSET_DURATION], &dur, sizeof(float));
        memcpy(&fp[ANIM_FRAME_OFFSET_EVENT_LEN], &ev_len, sizeof(uint32_t));
        if (ev_len > 0U) {
            memcpy(&fp[ANIM_FRAME_OFFSET_EVENT_TAG], TEST_ANIM_EVENT_TAG, (size_t)ev_len);
        }
    }

    size_t total_bytes = ANIM_HEADER_SIZE + (frame_count * ANIM_FRAME_RECORD_SIZE);
    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_animation_clip_load(tracked, buffer, total_bytes, &asset_data));
    TEST_CHECK_NOT_NULL(ctx, asset_data);

    AssetAnimationClip *clip = (AssetAnimationClip *)asset_data;
    TEST_CHECK_U32_EQ(ctx, clip->frame_count, TEST_ANIM_FRAME_COUNT);
    TEST_CHECK_TRUE(ctx, clip->loops);
    TEST_CHECK_FLOAT_NEAR(ctx, clip->total_duration_seconds, TEST_ANIM_FRAME_DURATION * (float)TEST_ANIM_FRAME_COUNT, MATH_EPSILON_F32);

    const AnimationFrame *f1 = NULL;
    TEST_CHECK_OK(ctx, asset_animation_clip_get_frame(clip, 1U, &f1));
    TEST_CHECK_TRUE(ctx, f1->has_event);
    TEST_CHECK_CSTR_EQ(ctx, f1->event_tag, TEST_ANIM_EVENT_TAG);

    TEST_CHECK_OK(ctx, loader_animation_clip_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_anim_clip_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vt = {0};
    TEST_CHECK_OK(ctx, loader_animation_clip_create_vtable(&vt));
    TEST_CHECK_TRUE(ctx, vt.can_hot_reload());
    TEST_CHECK_U32_EQ(ctx, vt.asset_type, ASSET_TYPE_ANIMATION_CLIP);

    void *out = NULL;
    TEST_CHECK_RESULT(ctx, loader_animation_clip_load(NULL, NULL, 0U, &out), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t short_buf[ANIM_HEADER_SIZE - 1U];
    memset(short_buf, 0, sizeof(short_buf));
    TEST_CHECK_RESULT(ctx, loader_animation_clip_load(ctx->allocator, short_buf, sizeof(short_buf), &out),
                      ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    uint8_t bad_magic[ANIM_HEADER_SIZE];
    memset(bad_magic, 0, sizeof(bad_magic));
    TEST_CHECK_RESULT(ctx, loader_animation_clip_load(ctx->allocator, bad_magic, sizeof(bad_magic), &out),
                      ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
}

static const TestCaseDesc LOADER_ANIM_CASES[] = {
    { TEST_LOADER_ANIM_CASE_NOMINAL, test_anim_clip_load_nominal_and_leak },
    { TEST_LOADER_ANIM_CASE_CORRUPT, test_anim_clip_corrupt_and_guards }
};

void test_loader_animation_clip_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_LOADER_ANIM_SUITE,
        .cases = LOADER_ANIM_CASES,
        .case_count = sizeof(LOADER_ANIM_CASES) / sizeof(LOADER_ANIM_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
