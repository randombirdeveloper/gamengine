#include "assets/test_loader_skeletal_clip.h"
#include <string.h>
#include <math.h>
#include "assets/loader_skeletal_clip.h"
#include "assets/loader_skeletal_clip_defs.h"
#include "assets/test_loader_skeletal_clip_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "memory/failing_allocator.h"

static size_t build_valid_skeletal_clip_bytes(uint8_t *buf, size_t max_bytes)
{
    size_t total = LOADER_SKELETAL_CLIP_HEADER_SIZE +
        (size_t)TEST_LOADER_SKELETAL_CLIP_TRACKS * LOADER_SKELETAL_CLIP_TRACK_HEADER_SIZE +
        (size_t)(TEST_LOADER_SKELETAL_CLIP_TRACKS * TEST_LOADER_SKELETAL_CLIP_KEYFRAMES) * LOADER_SKELETAL_CLIP_KEYFRAME_DISK_SIZE +
        (size_t)TEST_LOADER_SKELETAL_CLIP_MARKERS * LOADER_SKELETAL_CLIP_MARKER_DISK_SIZE;
    if (max_bytes < total) { return SIZE_ZERO; }
    memset(buf, (int)U32_ZERO, total);
    memcpy(buf + LOADER_SKELETAL_CLIP_HEADER_OFF_MAGIC, SKELETAL_CLIP_MAGIC, SKELETAL_CLIP_MAGIC_LEN);
    uint32_t version = SKELETAL_CLIP_FORMAT_VERSION;
    float duration = TEST_LOADER_SKELETAL_CLIP_DURATION;
    uint32_t tracks = TEST_LOADER_SKELETAL_CLIP_TRACKS;
    uint32_t markers = TEST_LOADER_SKELETAL_CLIP_MARKERS;
    memcpy(buf + LOADER_SKELETAL_CLIP_HEADER_OFF_VERSION, &version, sizeof(version));
    memcpy(buf + LOADER_SKELETAL_CLIP_HEADER_OFF_NAME, "fire", sizeof("fire"));
    memcpy(buf + LOADER_SKELETAL_CLIP_HEADER_OFF_DURATION, &duration, sizeof(duration));
    memcpy(buf + LOADER_SKELETAL_CLIP_HEADER_OFF_TRACKS, &tracks, sizeof(tracks));
    memcpy(buf + LOADER_SKELETAL_CLIP_HEADER_OFF_MARKERS, &markers, sizeof(markers));

    uint8_t *cursor = buf + LOADER_SKELETAL_CLIP_HEADER_SIZE;
    uint32_t j_idx = U32_ZERO;
    uint32_t kf_count = TEST_LOADER_SKELETAL_CLIP_KEYFRAMES;
    memcpy(cursor, &j_idx, sizeof(uint32_t));
    cursor += sizeof(uint32_t);
    memcpy(cursor, &kf_count, sizeof(uint32_t));
    cursor += sizeof(uint32_t);

    float t0 = TEST_LOADER_SKELETAL_CLIP_F32_ZERO;
    Vec3 pos0 = { TEST_LOADER_SKELETAL_CLIP_F32_ZERO, TEST_LOADER_SKELETAL_CLIP_F32_ZERO, TEST_LOADER_SKELETAL_CLIP_F32_ZERO };
    Quat rot0 = quat_identity();
    Vec3 scale0 = { TEST_LOADER_SKELETAL_CLIP_F32_ONE, TEST_LOADER_SKELETAL_CLIP_F32_ONE, TEST_LOADER_SKELETAL_CLIP_F32_ONE };
    memcpy(cursor, &t0, sizeof(float));
    cursor += sizeof(float);
    memcpy(cursor, &pos0, sizeof(Vec3));
    cursor += sizeof(Vec3);
    memcpy(cursor, &rot0, sizeof(Quat));
    cursor += sizeof(Quat);
    memcpy(cursor, &scale0, sizeof(Vec3));
    cursor += sizeof(Vec3);

    float t1 = TEST_LOADER_SKELETAL_CLIP_DURATION;
    Vec3 pos1 = { TEST_LOADER_SKELETAL_CLIP_F32_ZERO, TEST_LOADER_SKELETAL_CLIP_F32_ONE, TEST_LOADER_SKELETAL_CLIP_F32_ZERO };
    Quat rot1 = quat_identity();
    Vec3 scale1 = { TEST_LOADER_SKELETAL_CLIP_F32_ONE, TEST_LOADER_SKELETAL_CLIP_F32_ONE, TEST_LOADER_SKELETAL_CLIP_F32_ONE };
    memcpy(cursor, &t1, sizeof(float));
    cursor += sizeof(float);
    memcpy(cursor, &pos1, sizeof(Vec3));
    cursor += sizeof(Vec3);
    memcpy(cursor, &rot1, sizeof(Quat));
    cursor += sizeof(Quat);
    memcpy(cursor, &scale1, sizeof(Vec3));
    cursor += sizeof(Vec3);

    uint32_t ev_id = U32_ONE;
    float ev_time = 0.5f;
    memcpy(cursor, "muzzle_event", sizeof("muzzle_event"));
    cursor += SKELETON_MAX_NAME_BYTES;
    memcpy(cursor, &ev_id, sizeof(uint32_t));
    cursor += sizeof(uint32_t);
    memcpy(cursor, &ev_time, sizeof(float));
    return total;
}

static void test_loader_skeletal_clip_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    uint8_t buf[512] = {0};
    size_t total = build_valid_skeletal_clip_bytes(buf, sizeof(buf));
    TEST_CHECK_TRUE(ctx, total > SIZE_ZERO);

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_skeletal_clip_load(tracked, buf, total, &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetSkeletalClip *clip = (AssetSkeletalClip *)asset_data;
    TEST_CHECK_TRUE(ctx, strcmp(clip->name, "fire") == I32_ZERO);
    TEST_CHECK_FLOAT_NEAR(ctx, clip->duration_seconds, TEST_LOADER_SKELETAL_CLIP_DURATION, 0.001f);
    TEST_CHECK_U32_EQ(ctx, clip->track_count, TEST_LOADER_SKELETAL_CLIP_TRACKS);
    TEST_CHECK_U32_EQ(ctx, clip->marker_count, TEST_LOADER_SKELETAL_CLIP_MARKERS);
    TEST_CHECK_U32_EQ(ctx, clip->tracks[INDEX_FIRST].keyframe_count, TEST_LOADER_SKELETAL_CLIP_KEYFRAMES);
    TEST_CHECK_TRUE(ctx, strcmp(clip->markers[INDEX_FIRST].name, "muzzle_event") == I32_ZERO);

    TEST_CHECK_OK(ctx, loader_skeletal_clip_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_skeletal_clip_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_skeletal_clip_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_SKELETAL_CLIP);
    TEST_CHECK_TRUE(ctx, !loader_skeletal_clip_can_hot_reload());
    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t buf[512] = {0};
    size_t total = build_valid_skeletal_clip_bytes(buf, sizeof(buf));
    void *asset_data = NULL;

    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_load(NULL, buf, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_load(ctx->allocator, NULL, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_load(ctx->allocator, buf, total, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_load(ctx->allocator, buf, LOADER_SKELETAL_CLIP_HEADER_SIZE - U32_ONE, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t corrupt[512] = {0};
    memcpy(corrupt, buf, total);
    corrupt[LOADER_SKELETAL_CLIP_HEADER_OFF_MAGIC] = (uint8_t)'W';
    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    float zero_dur = TEST_LOADER_SKELETAL_CLIP_F32_ZERO;
    memcpy(corrupt + LOADER_SKELETAL_CLIP_HEADER_OFF_DURATION, &zero_dur, sizeof(zero_dur));
    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    float non_monotonic = -0.5f;
    size_t kf_time_off = LOADER_SKELETAL_CLIP_HEADER_SIZE + LOADER_SKELETAL_CLIP_TRACK_HEADER_SIZE;
    memcpy(corrupt + kf_time_off, &non_monotonic, sizeof(float));
    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_unload(NULL, (void *)0x1), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skeletal_clip_unload(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_loader_skeletal_clip_oom_sweep(TestCaseContext *ctx)
{
    uint8_t buf[512] = {0};
    size_t total = build_valid_skeletal_clip_bytes(buf, sizeof(buf));

    for (size_t fail_idx = SIZE_ZERO; fail_idx < 5U; fail_idx += SIZE_ONE) {
        FailingAllocator failer = {0};
        Allocator *failing = NULL;
        TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, fail_idx, true, &failing));

        TrackingAllocator tracker = {0};
        Allocator *tracked = NULL;
        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, failing, &tracked));

        void *asset_data = NULL;
        EngineResult res = loader_skeletal_clip_load(tracked, buf, total, &asset_data);
        if (res == ENGINE_RESULT_OK) {
            TEST_CHECK_OK(ctx, loader_skeletal_clip_unload(tracked, asset_data));
        }
        TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
    }
}

static const TestCaseDesc SKELETAL_CLIP_CASES[] = {
    { TEST_LOADER_SKELETAL_CLIP_CASE_NOMINAL, test_loader_skeletal_clip_nominal_and_leak },
    { TEST_LOADER_SKELETAL_CLIP_CASE_GUARDS, test_loader_skeletal_clip_corrupt_and_guards },
    { TEST_LOADER_SKELETAL_CLIP_CASE_OOM, test_loader_skeletal_clip_oom_sweep }
};

void test_loader_skeletal_clip_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_SKELETAL_CLIP_SUITE;
    suite.cases = SKELETAL_CLIP_CASES;
    suite.case_count = sizeof(SKELETAL_CLIP_CASES) / sizeof(SKELETAL_CLIP_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
