#include "renderer/passes_3d/test_skinned_mesh_pass.h"
#include <string.h>
#include "assets/skeletal_types.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_3d/mesh_gpu.h"
#include "renderer/passes_3d/skinned_mesh_pass.h"
#include "renderer/passes_3d/test_skinned_mesh_pass_defs.h"

static void test_invalid_arguments_and_limits(TestCaseContext *ctx)
{
    RhiCmdList cmd = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd, ctx->allocator, TEST_SKINNED_CMD_CAP));
    SkinnedMeshPassContext pass_ctx = {
        &cmd, (RhiPipelineHandle){1U, 1U}, (RhiTextureHandle){1U, 1U}, (RhiSamplerHandle){1U, 1U}, mat4_identity()
    };
    Mat4 palette[SKINNED_MESH_MAX_JOINTS] = {0};
    SkinnedMeshDrawItem item = {
        (RhiBufferHandle){1U, 1U}, (RhiBufferHandle){2U, 1U}, TEST_SKINNED_INDEX_COUNT,
        mat4_identity(), (Vec4){MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32},
        palette, TEST_SKINNED_JOINT_COUNT
    };
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(NULL, &item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(&pass_ctx, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    SkinnedMeshPassContext null_cmd = pass_ctx;
    null_cmd.commands = NULL;
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(&null_cmd, &item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    SkinnedMeshDrawItem bad_item = item;
    bad_item.vertex_buffer = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(&pass_ctx, &bad_item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    bad_item = item;
    bad_item.index_buffer = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(&pass_ctx, &bad_item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    bad_item = item;
    bad_item.index_count = SKINNED_MESH_PASS_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(&pass_ctx, &bad_item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    bad_item = item;
    bad_item.joint_count = SKINNED_MESH_PASS_COUNT_ZERO;
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(&pass_ctx, &bad_item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    bad_item = item;
    bad_item.joint_count = TEST_SKINNED_EXCESS_JOINTS;
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(&pass_ctx, &bad_item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    bad_item = item;
    bad_item.palette = NULL;
    TEST_CHECK_RESULT(ctx, skinned_mesh_pass_draw(&pass_ctx, &bad_item), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd));
}

static void test_command_recording(TestCaseContext *ctx)
{
    RhiCmdList cmd = {0};
    TEST_CHECK_OK(ctx, rhi_cmd_list_init(&cmd, ctx->allocator, TEST_SKINNED_CMD_CAP));
    SkinnedMeshPassContext pass_ctx = {
        &cmd, (RhiPipelineHandle){1U, 1U}, (RhiTextureHandle){2U, 1U}, (RhiSamplerHandle){3U, 1U}, mat4_identity()
    };
    Mat4 palette[SKINNED_MESH_MAX_JOINTS];
    for (uint32_t i = SKINNED_MESH_PASS_COUNT_ZERO; i < SKINNED_MESH_MAX_JOINTS; i += SKINNED_MESH_PASS_COUNT_ONE) {
        palette[i] = mat4_identity();
    }
    SkinnedMeshDrawItem item = {
        (RhiBufferHandle){4U, 1U}, (RhiBufferHandle){5U, 1U}, TEST_SKINNED_INDEX_COUNT,
        mat4_identity(), (Vec4){MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32},
        palette, TEST_SKINNED_JOINT_COUNT
    };
    TEST_CHECK_OK(ctx, skinned_mesh_pass_draw(&pass_ctx, &item));
    TEST_CHECK_TRUE(ctx, cmd.command_count >= U32_ONE);
    TEST_CHECK_OK(ctx, rhi_cmd_list_cleanup(&cmd));
}

static void test_cpu_skinning_reference(TestCaseContext *ctx)
{
    Mat4 palette[TEST_SKINNED_JOINT_COUNT];
    for (uint32_t i = SKINNED_MESH_PASS_COUNT_ZERO; i < TEST_SKINNED_JOINT_COUNT; i += SKINNED_MESH_PASS_COUNT_ONE) {
        palette[i] = mat4_identity();
    }
    SkinnedVertex vert = {0};
    vert.position = vec3_create(MATH_ZERO_F32, MATH_ONE_F32, MATH_ZERO_F32);
    vert.normal = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    vert.joint_indices[SKINNED_MESH_PASS_SLOT_ZERO] = (uint8_t)TEST_SKINNED_JOINT_0;
    vert.joint_weights[SKINNED_MESH_PASS_SLOT_ZERO] = TEST_SKINNED_WEIGHT_FULL;
    Vec3 out_pos = vec3_zero();
    Vec3 out_norm = vec3_zero();
    TEST_CHECK_OK(ctx, skinned_mesh_cpu_skin_vertex(&vert, palette, TEST_SKINNED_JOINT_COUNT, mat4_identity(), &out_pos, &out_norm));
    TEST_CHECK_FLOAT_NEAR(ctx, out_pos.y, MATH_ONE_F32, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, out_norm.z, MATH_ONE_F32, MATH_EPSILON_F32);
    palette[TEST_SKINNED_JOINT_0] = mat4_from_translation(vec3_create(MATH_ZERO_F32, TEST_SKINNED_OFFSET_TWO, MATH_ZERO_F32));
    palette[TEST_SKINNED_JOINT_1] = mat4_from_translation(vec3_create(MATH_ZERO_F32, TEST_SKINNED_OFFSET_FOUR, MATH_ZERO_F32));
    vert.joint_indices[INDEX_SECOND] = (uint8_t)TEST_SKINNED_JOINT_1;
    vert.joint_weights[INDEX_FIRST] = TEST_SKINNED_WEIGHT_HALF;
    vert.joint_weights[INDEX_SECOND] = TEST_SKINNED_WEIGHT_HALF;
    TEST_CHECK_OK(ctx, skinned_mesh_cpu_skin_vertex(&vert, palette, TEST_SKINNED_JOINT_COUNT, mat4_identity(), &out_pos, &out_norm));
    TEST_CHECK_FLOAT_NEAR(ctx, out_pos.y, MATH_ONE_F32 + TEST_SKINNED_EXPECTED_THREE, MATH_EPSILON_F32);
    vert.joint_indices[INDEX_FIRST] = (uint8_t)TEST_SKINNED_JOINT_COUNT;
    TEST_CHECK_RESULT(ctx, skinned_mesh_cpu_skin_vertex(&vert, palette, TEST_SKINNED_JOINT_COUNT, mat4_identity(), &out_pos, &out_norm), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skinned_mesh_cpu_skin_vertex(NULL, palette, TEST_SKINNED_JOINT_COUNT, mat4_identity(), &out_pos, &out_norm), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_gpu_upload_and_release(TestCaseContext *ctx)
{
    MockRhiDevice mock = {0};
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock, ctx->allocator));
    RhiDevice device = {0};
    mock_rhi_device_get_rhi_device(&mock, &device);
    SkinnedVertex vertices[TEST_SKINNED_VERTEX_COUNT] = {0};
    uint32_t indices[TEST_SKINNED_INDEX_COUNT] = {U32_ZERO, U32_ONE, U32_TWO, U32_ZERO, U32_TWO, TEST_SKINNED_U32_THREE};
    AssetSkinnedMesh mesh_data = {0};
    mesh_data.vertices = vertices;
    mesh_data.indices = indices;
    mesh_data.vertex_count = TEST_SKINNED_VERTEX_COUNT;
    mesh_data.index_count = TEST_SKINNED_INDEX_COUNT;
    mesh_data.total_bounds = aabb3_create(vec3_create(-MATH_ONE_F32, -MATH_ONE_F32, -MATH_ONE_F32), vec3_create(MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32));
    MeshGpu gpu_mesh = {0};
    TEST_CHECK_RESULT(ctx, skinned_mesh_gpu_upload(NULL, &mesh_data, &gpu_mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skinned_mesh_gpu_upload(&device, NULL, &gpu_mesh), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, skinned_mesh_gpu_upload(&device, &mesh_data, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    uint32_t corrupt_indices[TEST_SKINNED_INDEX_COUNT] = {TEST_SKINNED_VERTEX_COUNT + U32_ONE, U32_ONE, U32_TWO, U32_ZERO, U32_TWO, TEST_SKINNED_U32_THREE};
    AssetSkinnedMesh corrupt_mesh = mesh_data;
    corrupt_mesh.indices = corrupt_indices;
    TEST_CHECK_RESULT(ctx, skinned_mesh_gpu_upload(&device, &corrupt_mesh, &gpu_mesh), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_OK(ctx, skinned_mesh_gpu_upload(&device, &mesh_data, &gpu_mesh));
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(gpu_mesh.vertices));
    TEST_CHECK_TRUE(ctx, rhi_buffer_handle_is_valid(gpu_mesh.indices));
    TEST_CHECK_OK(ctx, mesh_gpu_release(&device, &gpu_mesh));
    TEST_CHECK_FALSE(ctx, rhi_buffer_handle_is_valid(gpu_mesh.vertices));
    TEST_CHECK_FALSE(ctx, rhi_buffer_handle_is_valid(gpu_mesh.indices));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock));
}

void test_skinned_mesh_pass_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_SKINNED_PASS_CASE_INVALID, test_invalid_arguments_and_limits},
        {TEST_SKINNED_PASS_CASE_RECORD, test_command_recording},
        {TEST_SKINNED_PASS_CASE_CPU_REF, test_cpu_skinning_reference},
        {TEST_SKINNED_PASS_CASE_UPLOAD, test_gpu_upload_and_release}
    };
    TestSuiteDesc suite = {TEST_SKINNED_PASS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
