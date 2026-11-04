#include "game/test_fps_skeletal_assets.h"
#include <math.h>
#include <string.h>
#include "assets/loader_skeletal_clip.h"
#include "assets/loader_skeleton.h"
#include "assets/loader_skinned_mesh.h"
#include "animation/skeleton_pose.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/test_fps_skeletal_assets_defs.h"
#include "memory/tracking_allocator.h"
#include "vfs/vfs_backend_os.h"
#include "vfs/vfs_context.h"

static EngineResult setup_assets_vfs(Allocator *allocator, VfsContext *vfs)
{
    EngineResult status = vfs_context_create(allocator, vfs);
    if (status != ENGINE_RESULT_OK) { return status; }
    VfsBackendOs *backend = NULL;
    status = vfs_backend_os_create(allocator, string_view_from_cstr(TEST_FPS_SKELETAL_ASSETS_PATH), true, &backend);
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_mount(vfs, string_view_from_cstr(TEST_FPS_SKELETAL_SCHEME_ASSETS),
            I32_ZERO, vfs_backend_os_as_backend(backend), true);
        if (status != ENGINE_RESULT_OK) {
            engine_result_ignore(vfs_backend_os_destroy(backend));
        }
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(vfs_context_destroy(vfs));
    }
    return status;
}
static bool same_skin_position(Vec3 a, Vec3 b)
{
    if (fabs((double)a.x - (double)b.x) > TEST_FPS_SKELETAL_SEAM_EPSILON ||
        fabs((double)a.y - (double)b.y) > TEST_FPS_SKELETAL_SEAM_EPSILON ||
        fabs((double)a.z - (double)b.z) > TEST_FPS_SKELETAL_SEAM_EPSILON) { return false; }
    return nearbyint((double)a.x / TEST_FPS_SKELETAL_SEAM_EPSILON) == nearbyint((double)b.x / TEST_FPS_SKELETAL_SEAM_EPSILON) &&
        nearbyint((double)a.y / TEST_FPS_SKELETAL_SEAM_EPSILON) == nearbyint((double)b.y / TEST_FPS_SKELETAL_SEAM_EPSILON) &&
        nearbyint((double)a.z / TEST_FPS_SKELETAL_SEAM_EPSILON) == nearbyint((double)b.z / TEST_FPS_SKELETAL_SEAM_EPSILON);
}
static void validate_skin_seams(TestCaseContext *ctx, const AssetSkinnedMesh *mesh)
{
    for (uint32_t first = U32_ZERO; first < mesh->vertex_count; first += U32_ONE) {
        const SkinnedVertex *a = &mesh->vertices[first];
        for (uint32_t second = first + U32_ONE; second < mesh->vertex_count; second += U32_ONE) {
            const SkinnedVertex *b = &mesh->vertices[second];
            if (!same_skin_position(a->position, b->position)) { continue; }
            for (uint32_t influence = U32_ZERO; influence < SKINNED_MESH_MAX_INFLUENCES; influence += U32_ONE) {
                TEST_CHECK_U32_EQ(ctx, a->joint_indices[influence], b->joint_indices[influence]);
                TEST_CHECK_FLOAT_NEAR(ctx, a->joint_weights[influence], b->joint_weights[influence], MATH_EPSILON_F32);
            }
        }
    }
}

static void test_arms_skinned_mesh(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, setup_assets_vfs(tracked, &vfs));

    uint8_t *bytes = NULL;
    size_t count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, vfs_context_read_entire_file(&vfs,
        string_view_from_cstr(TEST_FPS_SKELETAL_ARMS_SMESH), tracked, &bytes, &count));
    TEST_CHECK_TRUE(ctx, bytes != NULL);
    TEST_CHECK_TRUE(ctx, count > SIZE_ZERO);

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_skinned_mesh_load(tracked, bytes, count, &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetSkinnedMesh *mesh = (AssetSkinnedMesh *)asset_data;
    validate_skin_seams(ctx, mesh);
    TEST_CHECK_TRUE(ctx, mesh->vertex_count >= TEST_FPS_SKELETAL_MIN_PROD_VERTS);
    TEST_CHECK_TRUE(ctx, mesh->index_count >= TEST_FPS_SKELETAL_MIN_PROD_INDICES);
    TEST_CHECK_TRUE(ctx, mesh->submesh_count >= U32_ONE);
    TEST_CHECK_TRUE(ctx, mesh->total_bounds.max.z > TEST_FPS_SKELETAL_MIN_Z_DEPTH);

    TEST_CHECK_OK(ctx, loader_skinned_mesh_unload(tracked, asset_data));
    TEST_CHECK_OK(ctx, allocator_free(tracked, bytes, count));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_zombie_skinned_mesh(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, setup_assets_vfs(tracked, &vfs));

    uint8_t *bytes = NULL;
    size_t count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, vfs_context_read_entire_file(&vfs,
        string_view_from_cstr(TEST_FPS_SKELETAL_ZOMBIE_SMESH), tracked, &bytes, &count));
    TEST_CHECK_TRUE(ctx, bytes != NULL);
    TEST_CHECK_TRUE(ctx, count > SIZE_ZERO);

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_skinned_mesh_load(tracked, bytes, count, &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetSkinnedMesh *mesh = (AssetSkinnedMesh *)asset_data;
    validate_skin_seams(ctx, mesh);
    TEST_CHECK_TRUE(ctx, mesh->vertex_count >= TEST_FPS_SKELETAL_MIN_PROD_VERTS);
    TEST_CHECK_TRUE(ctx, mesh->index_count >= TEST_FPS_SKELETAL_MIN_PROD_INDICES);
    TEST_CHECK_TRUE(ctx, mesh->submesh_count >= U32_ONE);
    TEST_CHECK_TRUE(ctx, mesh->total_bounds.max.y > TEST_FPS_SKELETAL_MIN_Y_HEIGHT);

    TEST_CHECK_OK(ctx, loader_skinned_mesh_unload(tracked, asset_data));
    TEST_CHECK_OK(ctx, allocator_free(tracked, bytes, count));
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void validate_source_bind(TestCaseContext *ctx, const AssetSkeleton *skeleton)
{
    SkeletonPose *pose = NULL;
    TEST_CHECK_OK(ctx, skeleton_pose_create(ctx->allocator, skeleton->joint_count, &pose));
    TEST_CHECK_OK(ctx, skeleton_pose_reset_to_bind(pose, skeleton));
    Mat4 identity = mat4_identity();
    bool nonidentity_bind = false;
    for (uint32_t joint = U32_ZERO; joint < skeleton->joint_count; joint += U32_ONE) {
        for (size_t index = INDEX_FIRST; index < MAT4_SIZE; index += INDEX_STEP) {
            TEST_CHECK_FLOAT_NEAR(ctx, pose->palette_matrices[joint].m[index], identity.m[index], MATH_EPSILON_F32);
            if (fabsf(skeleton->joints[joint].inverse_bind_matrix.m[index] - identity.m[index]) > MATH_EPSILON_F32) {
                nonidentity_bind = true;
            }
        }
    }
    TEST_CHECK_TRUE(ctx, nonidentity_bind);
    TEST_CHECK_OK(ctx, skeleton_pose_destroy(pose));
}
static void test_skeletons(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, setup_assets_vfs(tracked, &vfs));

    uint8_t *arms_bytes = NULL;
    size_t arms_count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, vfs_context_read_entire_file(&vfs,
        string_view_from_cstr(TEST_FPS_SKELETAL_ARMS_SKEL), tracked, &arms_bytes, &arms_count));
    void *arms_skel_data = NULL;
    TEST_CHECK_OK(ctx, loader_skeleton_load(tracked, arms_bytes, arms_count, &arms_skel_data));
    AssetSkeleton *arms_skel = (AssetSkeleton *)arms_skel_data;
    TEST_CHECK_U32_EQ(ctx, arms_skel->joint_count, TEST_FPS_SKELETAL_SOURCE_ARMS_JOINTS);
    validate_source_bind(ctx, arms_skel);
    TEST_CHECK_TRUE(ctx, arms_skel->socket_count >= TEST_FPS_SKELETAL_ARMS_SOCKETS);
    TEST_CHECK_OK(ctx, loader_skeleton_unload(tracked, arms_skel_data));
    TEST_CHECK_OK(ctx, allocator_free(tracked, arms_bytes, arms_count));

    uint8_t *zombie_bytes = NULL;
    size_t zombie_count = SIZE_ZERO;
    TEST_CHECK_OK(ctx, vfs_context_read_entire_file(&vfs,
        string_view_from_cstr(TEST_FPS_SKELETAL_ZOMBIE_SKEL), tracked, &zombie_bytes, &zombie_count));
    void *zombie_skel_data = NULL;
    TEST_CHECK_OK(ctx, loader_skeleton_load(tracked, zombie_bytes, zombie_count, &zombie_skel_data));
    AssetSkeleton *zombie_skel = (AssetSkeleton *)zombie_skel_data;
    TEST_CHECK_U32_EQ(ctx, zombie_skel->joint_count, TEST_FPS_SKELETAL_SOURCE_NPC_JOINTS);
    validate_source_bind(ctx, zombie_skel);
    TEST_CHECK_TRUE(ctx, zombie_skel->socket_count >= TEST_FPS_SKELETAL_ZOMBIE_SOCKETS);
    TEST_CHECK_OK(ctx, loader_skeleton_unload(tracked, zombie_skel_data));
    TEST_CHECK_OK(ctx, allocator_free(tracked, zombie_bytes, zombie_count));

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_skeletal_clips(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));
    VfsContext vfs = {0};
    TEST_CHECK_OK(ctx, setup_assets_vfs(tracked, &vfs));

    static const char *const clip_uris[] = {
        TEST_FPS_SKELETAL_ARMS_CLIP_IDLE,
        TEST_FPS_SKELETAL_ARMS_CLIP_FIRE,
        TEST_FPS_SKELETAL_ZOMBIE_CLIP_IDLE,
        TEST_FPS_SKELETAL_ZOMBIE_CLIP_WALK
    };
    for (size_t i = SIZE_ZERO; i < sizeof(clip_uris) / sizeof(clip_uris[INDEX_FIRST]); i += SIZE_ONE) {
        uint8_t *bytes = NULL;
        size_t count = SIZE_ZERO;
        TEST_CHECK_OK(ctx, vfs_context_read_entire_file(&vfs,
            string_view_from_cstr(clip_uris[i]), tracked, &bytes, &count));
        void *clip_data = NULL;
        TEST_CHECK_OK(ctx, loader_skeletal_clip_load(tracked, bytes, count, &clip_data));
        AssetSkeletalClip *clip = (AssetSkeletalClip *)clip_data;
        TEST_CHECK_TRUE(ctx, clip->duration_seconds > MATH_ZERO_F32);
        TEST_CHECK_TRUE(ctx, clip->track_count >= U32_ONE);
        TEST_CHECK_OK(ctx, loader_skeletal_clip_unload(tracked, clip_data));
        TEST_CHECK_OK(ctx, allocator_free(tracked, bytes, count));
    }

    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

void test_fps_skeletal_assets_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_SKELETAL_CASE_ARMS, test_arms_skinned_mesh},
        {TEST_FPS_SKELETAL_CASE_ZOMBIE, test_zombie_skinned_mesh},
        {TEST_FPS_SKELETAL_CASE_SKELETON, test_skeletons},
        {TEST_FPS_SKELETAL_CASE_CLIPS, test_skeletal_clips}
    };
    TestSuiteDesc suite = {TEST_FPS_SKELETAL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
