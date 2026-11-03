#include "assets/test_loader_skeleton.h"
#include <string.h>
#include <math.h>
#include "assets/loader_skeleton.h"
#include "assets/loader_skeleton_defs.h"
#include "assets/test_loader_skeleton_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"
#include "memory/failing_allocator.h"

static size_t build_valid_skeleton_bytes(uint8_t *buf, size_t max_bytes)
{
    size_t total = LOADER_SKELETON_MIN_HEADER_SIZE +
        (size_t)TEST_LOADER_SKELETON_JOINTS * LOADER_SKELETON_JOINT_RECORD_SIZE +
        (size_t)TEST_LOADER_SKELETON_SOCKETS * LOADER_SKELETON_SOCKET_RECORD_SIZE;
    if (max_bytes < total) { return SIZE_ZERO; }
    memset(buf, (int)U32_ZERO, total);
    memcpy(buf + LOADER_SKELETON_HEADER_OFF_MAGIC, SKELETON_MAGIC, SKELETON_MAGIC_LEN);
    uint32_t version = SKELETON_FORMAT_VERSION;
    uint32_t joints = TEST_LOADER_SKELETON_JOINTS;
    uint32_t sockets = TEST_LOADER_SKELETON_SOCKETS;
    memcpy(buf + LOADER_SKELETON_HEADER_OFF_VERSION, &version, sizeof(version));
    memcpy(buf + LOADER_SKELETON_HEADER_OFF_JOINTS, &joints, sizeof(joints));
    memcpy(buf + LOADER_SKELETON_HEADER_OFF_SOCKETS, &sockets, sizeof(sockets));

    uint8_t *cursor = buf + LOADER_SKELETON_MIN_HEADER_SIZE;
    int32_t p0 = SKELETON_NO_PARENT;
    Mat4 id = mat4_identity();
    memcpy(cursor, "root", sizeof("root"));
    cursor += SKELETON_MAX_NAME_BYTES;
    memcpy(cursor, &p0, sizeof(int32_t));
    cursor += sizeof(int32_t);
    memcpy(cursor, &id, sizeof(Mat4));
    cursor += sizeof(Mat4);

    int32_t p1 = (int32_t)INDEX_FIRST;
    memcpy(cursor, "hand", sizeof("hand"));
    cursor += SKELETON_MAX_NAME_BYTES;
    memcpy(cursor, &p1, sizeof(int32_t));
    cursor += sizeof(int32_t);
    memcpy(cursor, &id, sizeof(Mat4));
    cursor += sizeof(Mat4);

    uint32_t s_joint = U32_ONE;
    memcpy(cursor, "muzzle", sizeof("muzzle"));
    cursor += SKELETON_MAX_NAME_BYTES;
    memcpy(cursor, &s_joint, sizeof(uint32_t));
    cursor += sizeof(uint32_t);
    memcpy(cursor, &id, sizeof(Mat4));
    return total;
}

static void test_loader_skeleton_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    uint8_t buf[512] = {0};
    size_t total = build_valid_skeleton_bytes(buf, sizeof(buf));
    TEST_CHECK_TRUE(ctx, total > SIZE_ZERO);

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_skeleton_load(tracked, buf, total, &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetSkeleton *skel = (AssetSkeleton *)asset_data;
    TEST_CHECK_U32_EQ(ctx, skel->joint_count, TEST_LOADER_SKELETON_JOINTS);
    TEST_CHECK_U32_EQ(ctx, skel->socket_count, TEST_LOADER_SKELETON_SOCKETS);
    TEST_CHECK_TRUE(ctx, strcmp(skel->joints[INDEX_FIRST].name, "root") == I32_ZERO);
    TEST_CHECK_TRUE(ctx, skel->joints[INDEX_FIRST].parent_index == SKELETON_NO_PARENT);
    TEST_CHECK_TRUE(ctx, strcmp(skel->joints[U32_ONE].name, "hand") == I32_ZERO);
    TEST_CHECK_TRUE(ctx, skel->joints[U32_ONE].parent_index == (int32_t)INDEX_FIRST);
    TEST_CHECK_TRUE(ctx, strcmp(skel->sockets[INDEX_FIRST].name, "muzzle") == I32_ZERO);
    TEST_CHECK_U32_EQ(ctx, skel->sockets[INDEX_FIRST].joint_index, U32_ONE);

    TEST_CHECK_OK(ctx, loader_skeleton_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_skeleton_corrupt_and_guards(TestCaseContext *ctx)
{
    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_skeleton_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_SKELETON);
    TEST_CHECK_TRUE(ctx, !loader_skeleton_can_hot_reload());
    TEST_CHECK_RESULT(ctx, loader_skeleton_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t buf[512] = {0};
    size_t total = build_valid_skeleton_bytes(buf, sizeof(buf));
    void *asset_data = NULL;

    TEST_CHECK_RESULT(ctx, loader_skeleton_load(NULL, buf, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skeleton_load(ctx->allocator, NULL, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skeleton_load(ctx->allocator, buf, total, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skeleton_load(ctx->allocator, buf, LOADER_SKELETON_MIN_HEADER_SIZE - U32_ONE, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    uint8_t corrupt[512] = {0};
    memcpy(corrupt, buf, total);
    corrupt[LOADER_SKELETON_HEADER_OFF_MAGIC] = (uint8_t)'X';
    TEST_CHECK_RESULT(ctx, loader_skeleton_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    uint32_t bad_version = 99U;
    memcpy(corrupt + LOADER_SKELETON_HEADER_OFF_VERSION, &bad_version, sizeof(bad_version));
    TEST_CHECK_RESULT(ctx, loader_skeleton_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    uint32_t bad_joints = SKELETON_MAX_JOINTS + U32_ONE;
    memcpy(corrupt + LOADER_SKELETON_HEADER_OFF_JOINTS, &bad_joints, sizeof(bad_joints));
    TEST_CHECK_RESULT(ctx, loader_skeleton_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    int32_t self_parent = (int32_t)INDEX_FIRST;
    memcpy(corrupt + LOADER_SKELETON_MIN_HEADER_SIZE + SKELETON_MAX_NAME_BYTES, &self_parent, sizeof(self_parent));
    TEST_CHECK_RESULT(ctx, loader_skeleton_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    memcpy(corrupt, buf, total);
    float nan_val = NAN;
    memcpy(corrupt + LOADER_SKELETON_MIN_HEADER_SIZE + SKELETON_MAX_NAME_BYTES + sizeof(int32_t), &nan_val, sizeof(nan_val));
    TEST_CHECK_RESULT(ctx, loader_skeleton_load(ctx->allocator, corrupt, total, &asset_data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_RESULT(ctx, loader_skeleton_unload(NULL, (void *)0x1), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_skeleton_unload(ctx->allocator, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_loader_skeleton_oom_sweep(TestCaseContext *ctx)
{
    uint8_t buf[512] = {0};
    size_t total = build_valid_skeleton_bytes(buf, sizeof(buf));

    for (size_t fail_idx = SIZE_ZERO; fail_idx < 4U; fail_idx += SIZE_ONE) {
        FailingAllocator failer = {0};
        Allocator *failing = NULL;
        TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, fail_idx, true, &failing));

        TrackingAllocator tracker = {0};
        Allocator *tracked = NULL;
        TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, failing, &tracked));

        void *asset_data = NULL;
        EngineResult res = loader_skeleton_load(tracked, buf, total, &asset_data);
        if (res == ENGINE_RESULT_OK) {
            TEST_CHECK_OK(ctx, loader_skeleton_unload(tracked, asset_data));
        }
        TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
    }
}

static const TestCaseDesc SKELETON_CASES[] = {
    { TEST_LOADER_SKELETON_CASE_NOMINAL, test_loader_skeleton_nominal_and_leak },
    { TEST_LOADER_SKELETON_CASE_GUARDS, test_loader_skeleton_corrupt_and_guards },
    { TEST_LOADER_SKELETON_CASE_OOM, test_loader_skeleton_oom_sweep }
};

void test_loader_skeleton_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_SKELETON_SUITE;
    suite.cases = SKELETON_CASES;
    suite.case_count = sizeof(SKELETON_CASES) / sizeof(SKELETON_CASES[INDEX_FIRST]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
