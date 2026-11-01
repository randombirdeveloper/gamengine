#include "game/test_fps_view_mesh.h"
#include <string.h>
#include "assets/mesh_3d_types.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"
#include "game/fps_view_mesh.h"
#include "game/test_fps_view_mesh_defs.h"

static void test_fps_view_mesh_guards_case(TestCaseContext *ctx)
{
    AssetMesh3D *mesh = NULL;
    TEST_CHECK_RESULT(ctx, fps_view_mesh_load_vfs(NULL, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_view_mesh_load_vfs(ctx->allocator, NULL, FPS_PATH_ZOMBIE_OBJ, &mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_view_mesh_load_vfs(ctx->allocator, NULL, NULL, &mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_view_mesh_load_vfs(ctx->allocator, NULL, FPS_PATH_ZOMBIE_OBJ, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    fps_view_mesh_free(NULL, NULL);
    fps_view_mesh_free(ctx->allocator, NULL);

    fps_view_mesh_draw(NULL, NULL, NULL, vec3_zero(), 0.0f, 0.0f, vec3_one(), 0xFFFFFFFF, vec3_one());
}

static void test_fps_view_mesh_draw_case(TestCaseContext *ctx)
{
    AssetMesh3D mesh;
    memset(&mesh, 0, sizeof(AssetMesh3D));
    TEST_CHECK_OK(ctx, mesh_3d_init(&mesh, ctx->allocator, 3U, 3U));

    mesh.vertices[0].position = vec3_create(-0.5f, 0.0f, 0.0f);
    mesh.vertices[1].position = vec3_create(0.5f, 0.0f, 0.0f);
    mesh.vertices[2].position = vec3_create(0.0f, 1.0f, 0.0f);
    mesh.indices[0] = 0U;
    mesh.indices[1] = 1U;
    mesh.indices[2] = 2U;

    uint32_t pixels[TEST_FPS_VIEW_MESH_WIDTH * TEST_FPS_VIEW_MESH_HEIGHT];
    float depth[TEST_FPS_VIEW_MESH_WIDTH * TEST_FPS_VIEW_MESH_HEIGHT];
    memset(pixels, 0, sizeof(pixels));
    for (size_t i = 0; i < TEST_FPS_VIEW_MESH_WIDTH * TEST_FPS_VIEW_MESH_HEIGHT; i++) depth[i] = 0.0f;

    Sw3dTarget target;
    sw3d_target_init(&target, pixels, depth, TEST_FPS_VIEW_MESH_WIDTH, TEST_FPS_VIEW_MESH_HEIGHT);

    Sw3dCamera cam;
    sw3d_camera_init(&cam, vec3_create(0.0f, 0.5f, -2.0f), 0.0f, 0.0f, 60.0f, TEST_FPS_VIEW_MESH_WIDTH, TEST_FPS_VIEW_MESH_HEIGHT);

    Vec3 light = vec3_normalize(vec3_create(1.0f, 1.0f, -1.0f));
    fps_view_mesh_draw(&target, &cam, &mesh, vec3_zero(), 0.0f, 0.0f, vec3_one(), 0xFF38BDF8, light);

    TEST_CHECK_OK(ctx, mesh_3d_cleanup(&mesh));
}

static const TestCaseDesc k_fps_view_mesh_cases[] = {
    {TEST_CASE_MESH_GUARDS, test_fps_view_mesh_guards_case},
    {TEST_CASE_MESH_DRAW, test_fps_view_mesh_draw_case}
};

static const TestSuiteDesc k_fps_view_mesh_suite = {
    TEST_FPS_VIEW_MESH_SUITE_NAME,
    k_fps_view_mesh_cases,
    sizeof(k_fps_view_mesh_cases) / sizeof(k_fps_view_mesh_cases[INDEX_FIRST])
};

void test_fps_view_mesh_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_view_mesh_suite);
}
