#include "integration/test_3d_expansion_zero_regression.h"
#include <string.h>
#include "audio/audio_defs.h"
#include "audio/audio_spatial3d.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "integration/test_3d_expansion_zero_regression_defs.h"
#include "memory/tracking_allocator.h"
#include "physics/physics_3d/world_3d.h"
#include "renderer/core/render_graph.h"
#include "scene/scene_defs.h"
#include "vfs/vfs_backend_os.h"

typedef struct PassExecCounter {
    uint32_t execute_count;
} PassExecCounter;

static EngineResult mock_pass_prepare(void *self, RenderGraphContext *ctx)
{
    (void)self;
    (void)ctx;
    return ENGINE_RESULT_OK;
}

static EngineResult mock_pass_execute(void *self, RenderGraphContext *ctx)
{
    (void)ctx;
    PassExecCounter *counter = (PassExecCounter *)self;
    if (counter != NULL) {
        counter->execute_count += TEST_U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

static void mock_pass_cleanup(void *self, Allocator *allocator)
{
    (void)self;
    (void)allocator;
}

static const RenderPassVTable MOCK_PASS_VT = {
    .prepare = mock_pass_prepare,
    .execute = mock_pass_execute,
    .cleanup = mock_pass_cleanup
};

static EngineResult read_file_os(
    Allocator *allocator,
    const char *path,
    uint8_t **out_bytes,
    size_t *out_size)
{
    VfsBackendOs *os_back = NULL;
    EngineResult res = vfs_backend_os_create(allocator, string_view_from_cstr(TEST_VFS_ROOT_DOT), false, &os_back);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    VfsBackend backend = vfs_backend_os_as_backend(os_back);
    res = vfs_backend_read_all(&backend, string_view_from_cstr(path), allocator, out_bytes, out_size);
    engine_result_ignore(vfs_backend_os_destroy(os_back));
    return res;
}

static void test_3d_expansion_scenes_coexistence_fn(TestCaseContext *ctx)
{
    uint8_t *bytes_2d = NULL;
    size_t size_2d = (size_t)TEST_U32_ZERO;
    TEST_CHECK_OK(ctx, read_file_os(ctx->allocator, TEST_PATH_SCENE_2D, &bytes_2d, &size_2d));
    TEST_CHECK_NOT_NULL(ctx, bytes_2d);
    TEST_CHECK_TRUE(ctx, size_2d >= sizeof(SceneHeader));

    const SceneHeader *hdr_2d = (const SceneHeader *)bytes_2d;
    TEST_CHECK_U32_EQ(ctx, (uint32_t)memcmp(hdr_2d->magic, SCENE_MAGIC, SCENE_MAGIC_LEN), TEST_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, hdr_2d->version, SCENE_FORMAT_VERSION);

    uint8_t *bytes_3d = NULL;
    size_t size_3d = (size_t)TEST_U32_ZERO;
    TEST_CHECK_OK(ctx, read_file_os(ctx->allocator, TEST_PATH_SCENE_3D, &bytes_3d, &size_3d));
    TEST_CHECK_NOT_NULL(ctx, bytes_3d);
    TEST_CHECK_TRUE(ctx, size_3d >= sizeof(SceneHeader));

    const SceneHeader *hdr_3d = (const SceneHeader *)bytes_3d;
    TEST_CHECK_U32_EQ(ctx, (uint32_t)memcmp(hdr_3d->magic, SCENE_MAGIC, SCENE_MAGIC_LEN), TEST_U32_ZERO);
    TEST_CHECK_U32_EQ(ctx, hdr_3d->version, SCENE_FORMAT_VERSION);

    engine_result_ignore(allocator_free(ctx->allocator, bytes_2d, size_2d));
    engine_result_ignore(allocator_free(ctx->allocator, bytes_3d, size_3d));
}

static void test_3d_expansion_hybrid_simulation_and_passes_fn(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    RenderGraph graph;
    TEST_CHECK_OK(ctx, render_graph_init(&graph, tracked));

    PassExecCounter counters[TEST_EXPECTED_PASS_COUNT];
    memset(counters, (int)TEST_U32_ZERO, sizeof(counters));

    const char *pass_names[TEST_EXPECTED_PASS_COUNT] = {
        TEST_PASS_SHADOW_NAME,
        TEST_PASS_FORWARD_NAME,
        TEST_PASS_SKYBOX_NAME,
        TEST_PASS_SPRITE_NAME,
        TEST_PASS_UI_NAME
    };

    for (uint32_t p = TEST_U32_ZERO; p < TEST_EXPECTED_PASS_COUNT; p += TEST_U32_ONE) {
        TEST_CHECK_OK(ctx, render_graph_add_pass(&graph, pass_names[p], &MOCK_PASS_VT, &counters[p]));
    }
    TEST_CHECK_U32_EQ(ctx, (uint32_t)render_graph_pass_count(&graph), TEST_EXPECTED_PASS_COUNT);

    RenderGraphContext exec_ctx = {0};
    TEST_CHECK_OK(ctx, render_graph_execute(&graph, &exec_ctx));

    for (uint32_t p = TEST_U32_ZERO; p < TEST_EXPECTED_PASS_COUNT; p += TEST_U32_ONE) {
        TEST_CHECK_U32_EQ(ctx, counters[p].execute_count, TEST_U32_ONE);
    }
    TEST_CHECK_OK(ctx, render_graph_cleanup(&graph));

    Vec3 gravity = vec3_create(TEST_FLOAT_ZERO, TEST_GRAVITY_Y, TEST_FLOAT_ZERO);
    World3D world = {0};
    TEST_CHECK_OK(ctx, world_3d_init(&world, tracked, gravity));

    RigidBody3DComponent ground_body = {0};
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&ground_body, BODY_TYPE_3D_STATIC, TEST_FLOAT_ZERO));
    Collider3DComponent ground_col = {0};
    Vec3 ground_ext = vec3_create(TEST_GROUND_EXTENT, TEST_GROUND_THICKNESS, TEST_GROUND_EXTENT);
    TEST_CHECK_OK(ctx, collider_3d_init_box(&ground_col, ground_ext));
    Transform3D ground_trans = transform3d_identity();
    ground_trans.position = vec3_create(TEST_FLOAT_ZERO, TEST_GROUND_POS_Y, TEST_FLOAT_ZERO);

    EntityId ground_entity = { TEST_ENTITY_GROUND_ID, TEST_ENTITY_GEN };
    uint32_t ground_idx = TEST_U32_ZERO;
    TEST_CHECK_OK(ctx, world_3d_add_body(&world, ground_entity, &ground_body, &ground_col, &ground_trans, &ground_idx));

    RigidBody3DComponent sphere_body = {0};
    TEST_CHECK_OK(ctx, rigidbody_3d_init(&sphere_body, BODY_TYPE_3D_DYNAMIC, TEST_BODY_MASS));
    Collider3DComponent sphere_col = {0};
    TEST_CHECK_OK(ctx, collider_3d_init_sphere(&sphere_col, TEST_SPHERE_RADIUS));
    Transform3D sphere_trans = transform3d_identity();
    sphere_trans.position = vec3_create(TEST_FLOAT_ZERO, TEST_START_Y, TEST_FLOAT_ZERO);

    EntityId sphere_entity = { TEST_ENTITY_SPHERE_ID, TEST_ENTITY_GEN };
    uint32_t sphere_idx = TEST_U32_ZERO;
    TEST_CHECK_OK(ctx, world_3d_add_body(&world, sphere_entity, &sphere_body, &sphere_col, &sphere_trans, &sphere_idx));

    for (uint32_t s = TEST_U32_ZERO; s < TEST_EXPECTED_STEPS; s += TEST_U32_ONE) {
        TEST_CHECK_OK(ctx, world_3d_step(&world, TEST_DELTA_T));
    }

    Transform3D final_trans = {0};
    TEST_CHECK_OK(ctx, world_3d_get_transform(&world, sphere_idx, &final_trans));
    TEST_CHECK_TRUE(ctx, final_trans.position.y < TEST_START_Y);

    Ray3 ray = ray3_create(
        vec3_create(TEST_FLOAT_ZERO, TEST_RAY_ORIGIN_Y, TEST_FLOAT_ZERO),
        vec3_create(TEST_FLOAT_ZERO, TEST_RAY_DIR_DOWN_Y, TEST_FLOAT_ZERO)
    );
    PhysicsRayHit3D hit = {0};
    TEST_CHECK_OK(ctx, world_3d_raycast(&world, ray, TEST_RAY_DIST, PHYSICS_LAYER_ALL, &hit));
    TEST_CHECK_TRUE(ctx, hit.has_hit);
    TEST_CHECK_U32_EQ(ctx, hit.entity.index, TEST_ENTITY_SPHERE_ID);

    TEST_CHECK_OK(ctx, world_3d_cleanup(&world));

    AudioSpatialListener listener = audio_spatial_listener_default();
    AudioSpatialEmitter emitter = audio_spatial_emitter_default();
    emitter.pos_z = TEST_AUDIO_EMITTER_Z;
    emitter.min_distance = TEST_AUDIO_DIST_MIN;
    emitter.max_distance = TEST_AUDIO_DIST_MAX;

    float attenuation = TEST_FLOAT_ZERO;
    float pan = TEST_FLOAT_ZERO;
    audio_spatial_calculate(&listener, &emitter, &attenuation, &pan);
    TEST_CHECK_TRUE(ctx, attenuation > AUDIO_VOLUME_MIN && attenuation < AUDIO_VOLUME_MAX);

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc HYBRID_3D_CASES[] = {
    { TEST_3D_CASE_SCENES, test_3d_expansion_scenes_coexistence_fn },
    { TEST_3D_CASE_HYBRID_SIM, test_3d_expansion_hybrid_simulation_and_passes_fn }
};

void test_3d_expansion_zero_regression_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_3D_REGRESSION_SUITE_NAME;
    suite.cases = HYBRID_3D_CASES;
    suite.case_count = sizeof(HYBRID_3D_CASES) / sizeof(HYBRID_3D_CASES[TEST_U32_ZERO]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
