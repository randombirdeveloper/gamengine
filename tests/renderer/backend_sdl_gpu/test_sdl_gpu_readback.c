#include "renderer/backend_sdl_gpu/test_sdl_gpu_readback.h"
#include <SDL3/SDL.h>
#include "assets/loader_texture.h"
#include "core/core_defs.h"
#include "core/engine_bootstrap_mounts.h"
#include "framework/test_assertions.h"
#include "math/mat4.h"
#include "renderer/backend_sdl_gpu/sdl_gpu_readback.h"
#include "renderer/passes_3d/decal_pass.h"
#include "renderer/passes_3d/mesh_pipeline.h"
#include "renderer/rhi/test_rhi_readback_defs.h"
#include "vfs/vfs_backend_os.h"
#include "vfs/vfs_context.h"

static void test_headless(TestCaseContext *context)
{
    SdlGpuDevice backend = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(context, sdl_gpu_device_init(&backend, context->allocator, NULL, NULL));
    sdl_gpu_device_get_rhi_device(&backend, &device);
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_BGRA8_UNORM,
        TEST_READBACK_WIDTH, TEST_READBACK_WIDTH, U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_COLOR_TARGET};
    RhiTextureHandle handle = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(context, rhi_device_create_texture(&device, &desc, &handle));
    uint32_t pixels[TEST_READBACK_PIXELS] = {0};
    TEST_CHECK_OK(context, sdl_gpu_read_texture(&backend, handle, pixels, sizeof(pixels)));
    TEST_CHECK_RESULT(context, sdl_gpu_read_texture(&backend, handle, pixels, SIZE_ONE), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    backend.lifecycle.is_frame_active = true;
    TEST_CHECK_RESULT(context, sdl_gpu_read_texture(&backend, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_CORRUPT_STATE);
    backend.lifecycle.is_frame_active = false;
    TEST_CHECK_RESULT(context, sdl_gpu_read_texture(NULL, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, handle));
    TEST_CHECK_RESULT(context, sdl_gpu_read_texture(&backend, handle, pixels, sizeof(pixels)), ENGINE_RESULT_ERR_STALE_HANDLE);
    TEST_CHECK_OK(context, sdl_gpu_device_cleanup(&backend));
}

static EngineResult render_decal_roi_pass(
    Allocator *allocator, SdlGpuDevice *backend, RhiDevice *device,
    RhiTextureHandle color_target, RhiTextureHandle depth_target, const DecalPassContext *base_ctx,
    RhiTextureHandle normal_tex, const DecalPassInstance *inst, uint32_t out_pixels[TEST_DECAL_ROI_PIXELS])
{
    RhiCmdList cmds = {0};
    EngineResult status = rhi_cmd_list_init(&cmds, allocator, TEST_DECAL_CMD_CAP);
    if (status != ENGINE_RESULT_OK) { return status; }
    RhiRenderPassDesc pass = {0};
    pass.color_attachment_count = U32_ONE;
    pass.color_attachments[INDEX_FIRST].texture = color_target;
    pass.color_attachments[INDEX_FIRST].load_op = RHI_LOAD_OP_CLEAR;
    pass.color_attachments[INDEX_FIRST].store_op = RHI_STORE_OP_STORE;
    pass.has_depth_stencil = true;
    pass.depth_stencil_attachment.texture = depth_target;
    pass.depth_stencil_attachment.load_op = RHI_LOAD_OP_CLEAR;
    pass.depth_stencil_attachment.store_op = RHI_STORE_OP_STORE;
    pass.depth_stencil_attachment.clear_depth = TEST_DECAL_F32_ONE;
    status = rhi_cmd_begin_render_pass(&cmds, &pass);
    RhiViewport vp = {TEST_DECAL_F32_ZERO, TEST_DECAL_F32_ZERO, (float)TEST_DECAL_ROI_DIM, (float)TEST_DECAL_ROI_DIM, TEST_DECAL_F32_ZERO, TEST_DECAL_F32_ONE};
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_set_viewport(&cmds, &vp); }
    DecalPassContext ctx = *base_ctx;
    ctx.commands = &cmds;
    ctx.material_normals[INDEX_FIRST] = normal_tex;
    if (status == ENGINE_RESULT_OK) { status = decal_pass_record(&ctx, inst, SIZE_ONE); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_end_render_pass(&cmds); }
    if (status == ENGINE_RESULT_OK) { status = rhi_device_submit_command_list(device, &cmds); }
    if (status == ENGINE_RESULT_OK) {
        status = sdl_gpu_read_texture(backend, color_target, out_pixels, (size_t)TEST_DECAL_ROI_PIXELS * sizeof(uint32_t));
    }
    engine_result_ignore(rhi_cmd_list_cleanup(&cmds));
    return status;
}

static EngineResult load_vfs_texture(
    Allocator *allocator, const VfsContext *vfs, RhiDevice *device, const char *uri, RhiTextureHandle *out_tex)
{
    uint8_t *bytes = NULL;
    size_t count = SIZE_ZERO;
    EngineResult status = vfs_context_read_entire_file(vfs, string_view_from_cstr(uri), allocator, &bytes, &count);
    if (status != ENGINE_RESULT_OK) { return status; }
    void *data = NULL;
    status = loader_texture_load(allocator, bytes, count, &data);
    engine_result_ignore(allocator_free(allocator, bytes, count));
    if (status != ENGINE_RESULT_OK) { return status; }
    const AssetTexture *tex = (const AssetTexture *)data;
    RhiTextureDesc desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        tex->width, tex->height, U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
    status = rhi_device_create_texture(device, &desc, out_tex);
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_texture(device, *out_tex, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
            tex->width, tex->height, tex->pixels, (size_t)tex->width * tex->channels);
    }
    engine_result_ignore(loader_texture_unload(allocator, data));
    return status;
}

static uint32_t check_roi_diff_and_hash(
    TestCaseContext *context, const uint32_t pixels_flat[TEST_DECAL_ROI_PIXELS],
    const uint32_t pixels_rel[TEST_DECAL_ROI_PIXELS], uint32_t min_diff, uint32_t min_delta)
{
    uint32_t diff = U32_ZERO;
    uint32_t brighter = U32_ZERO;
    uint32_t darker = U32_ZERO;
    uint32_t max_d = U32_ZERO;
    uint32_t hash = TEST_DECAL_HASH_BASIS;
    for (uint32_t y = TEST_DECAL_ROI_MIN_Y; y <= TEST_DECAL_ROI_MAX_Y; y += U32_ONE) {
        for (uint32_t x = TEST_DECAL_ROI_MIN_X; x <= TEST_DECAL_ROI_MAX_X; x += U32_ONE) {
            uint32_t c_flat = pixels_flat[y * TEST_DECAL_ROI_DIM + x] & TEST_DECAL_BYTE_MASK;
            uint32_t c_rel = pixels_rel[y * TEST_DECAL_ROI_DIM + x] & TEST_DECAL_BYTE_MASK;
            hash = (hash ^ c_rel) * TEST_DECAL_HASH_PRIME;
            if (c_rel != c_flat) {
                diff += U32_ONE;
                uint32_t d = (c_rel > c_flat) ? (c_rel - c_flat) : (c_flat - c_rel);
                if (d > max_d) { max_d = d; }
                if (c_rel > c_flat) { brighter += U32_ONE; } else { darker += U32_ONE; }
            }
        }
    }
    TEST_CHECK_TRUE(context, diff >= min_diff);
    TEST_CHECK_TRUE(context, brighter > U32_ZERO);
    TEST_CHECK_TRUE(context, darker > U32_ZERO);
    TEST_CHECK_TRUE(context, max_d >= min_delta);
    return hash;
}

static void test_decal_normal_height_gpu_roi(TestCaseContext *context)
{
    TEST_CHECK_TRUE(context, SDL_InitSubSystem(SDL_INIT_VIDEO));
    SDL_Window *window = SDL_CreateWindow(
        TEST_SDL_READBACK_SUITE, (int)TEST_DECAL_ROI_DIM, (int)TEST_DECAL_ROI_DIM, SDL_WINDOW_HIDDEN);
    TEST_CHECK_TRUE(context, window != NULL);
    SdlGpuDevice backend = {0};
    RhiDevice device = {0};
    TEST_CHECK_OK(context, sdl_gpu_device_init(&backend, context->allocator, window, NULL));
    sdl_gpu_device_get_rhi_device(&backend, &device);
    VfsContext vfs = {0};
    VfsBackendOs *os_shaders = NULL;
    VfsBackendOs *os_assets = NULL;
    TEST_CHECK_OK(context, vfs_context_create(context->allocator, &vfs));
    TEST_CHECK_OK(context, vfs_backend_os_create(
        context->allocator, string_view_from_cstr(ENGINE_BOOTSTRAP_PATH_SHADERS), true, &os_shaders));
    TEST_CHECK_OK(context, vfs_context_mount(
        &vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_SCHEME_SHADERS), I32_ZERO, vfs_backend_os_as_backend(os_shaders), true));
    TEST_CHECK_OK(context, vfs_backend_os_create(
        context->allocator, string_view_from_cstr(ENGINE_BOOTSTRAP_PATH_ASSETS), true, &os_assets));
    TEST_CHECK_OK(context, vfs_context_mount(
        &vfs, string_view_from_cstr(ENGINE_BOOTSTRAP_SCHEME_ASSETS), I32_ZERO, vfs_backend_os_as_backend(os_assets), true));

    RhiPipelineHandle pipeline = RHI_PIPELINE_HANDLE_INVALID;
    TEST_CHECK_OK(context, mesh_pipeline_create_decals(&device, context->allocator, &vfs,
        string_view_from_cstr(TEST_DECAL_VERTEX_SHADER), string_view_from_cstr(TEST_DECAL_FRAGMENT_SHADER), &pipeline));

    RhiTextureDesc color_desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_BGRA8_UNORM,
        TEST_DECAL_ROI_DIM, TEST_DECAL_ROI_DIM, U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_COLOR_TARGET};
    RhiTextureDesc depth_desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_D32_FLOAT,
        TEST_DECAL_ROI_DIM, TEST_DECAL_ROI_DIM, U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET};
    RhiTextureDesc tex_desc = {RHI_TEXTURE_DIMENSION_2D, RHI_TEXTURE_FORMAT_RGBA8_UNORM,
        TEST_DECAL_TEX_DIM, TEST_DECAL_TEX_DIM, U32_ONE, U32_ONE, U32_ONE, RHI_TEXTURE_USAGE_SAMPLING};
    RhiTextureHandle color_target = RHI_TEXTURE_HANDLE_INVALID;
    RhiTextureHandle depth_target = RHI_TEXTURE_HANDLE_INVALID;
    RhiTextureHandle albedo_tex = RHI_TEXTURE_HANDLE_INVALID;
    RhiTextureHandle flat_normal_tex = RHI_TEXTURE_HANDLE_INVALID;
    RhiTextureHandle relief_normal_tex = RHI_TEXTURE_HANDLE_INVALID;
    TEST_CHECK_OK(context, rhi_device_create_texture(&device, &color_desc, &color_target));
    TEST_CHECK_OK(context, rhi_device_create_texture(&device, &depth_desc, &depth_target));
    TEST_CHECK_OK(context, rhi_device_create_texture(&device, &tex_desc, &albedo_tex));
    TEST_CHECK_OK(context, rhi_device_create_texture(&device, &tex_desc, &flat_normal_tex));
    TEST_CHECK_OK(context, rhi_device_create_texture(&device, &tex_desc, &relief_normal_tex));

    uint32_t albedo_px[TEST_DECAL_TEX_PIXELS] = {0};
    uint32_t flat_px[TEST_DECAL_TEX_PIXELS] = {0};
    uint32_t relief_px[TEST_DECAL_TEX_PIXELS] = {0};
    for (uint32_t y = U32_ZERO; y < TEST_DECAL_TEX_DIM; y += U32_ONE) {
        for (uint32_t x = U32_ZERO; x < TEST_DECAL_TEX_DIM; x += U32_ONE) {
            uint32_t idx = y * TEST_DECAL_TEX_DIM + x;
            albedo_px[idx] = TEST_DECAL_UNIFORM_ALBEDO;
            flat_px[idx] = TEST_DECAL_FLAT_NORMAL;
            relief_px[idx] = (x < TEST_DECAL_TEX_HALF) ? TEST_DECAL_RIM_NORMAL_HEIGHT : TEST_DECAL_CAVITY_NORMAL_HEIGHT;
        }
    }
    size_t pitch = (size_t)TEST_DECAL_TEX_DIM * sizeof(uint32_t);
    TEST_CHECK_OK(context, rhi_device_update_texture(&device, albedo_tex, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
        TEST_DECAL_TEX_DIM, TEST_DECAL_TEX_DIM, albedo_px, pitch));
    TEST_CHECK_OK(context, rhi_device_update_texture(&device, flat_normal_tex, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
        TEST_DECAL_TEX_DIM, TEST_DECAL_TEX_DIM, flat_px, pitch));
    TEST_CHECK_OK(context, rhi_device_update_texture(&device, relief_normal_tex, U32_ZERO, U32_ZERO, U32_ZERO, U32_ZERO,
        TEST_DECAL_TEX_DIM, TEST_DECAL_TEX_DIM, relief_px, pitch));

    RhiSamplerDesc samp_desc = {
        RHI_FILTER_MODE_NEAREST, RHI_FILTER_MODE_NEAREST, RHI_FILTER_MODE_NEAREST,
        RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE, RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE, RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE,
        TEST_DECAL_F32_ONE
    };
    RhiSamplerHandle sampler = RHI_SAMPLER_HANDLE_INVALID;
    TEST_CHECK_OK(context, rhi_device_create_sampler(&device, &samp_desc, &sampler));
    RhiBufferDesc vb_desc = {(size_t)DECAL_PASS_MAX_POLY_VERTS * sizeof(Vertex3D), RHI_BUFFER_USAGE_VERTEX};
    RhiBufferDesc ib_desc = {(size_t)DECAL_PASS_MAX_POLY_INDICES * sizeof(uint32_t), RHI_BUFFER_USAGE_INDEX};
    RhiBufferHandle vb = RHI_BUFFER_HANDLE_INVALID;
    RhiBufferHandle ib = RHI_BUFFER_HANDLE_INVALID;
    TEST_CHECK_OK(context, rhi_device_create_buffer(&device, &vb_desc, &vb));
    TEST_CHECK_OK(context, rhi_device_create_buffer(&device, &ib_desc, &ib));

    Vec3 norm = vec3_create(TEST_DECAL_F32_ZERO, TEST_DECAL_F32_ZERO, TEST_DECAL_F32_ONE);
    Vec3 tangent = vec3_create(TEST_DECAL_F32_ONE, TEST_DECAL_F32_ZERO, TEST_DECAL_F32_ZERO);
    Vec3 bitangent = vec3_create(TEST_DECAL_F32_ZERO, TEST_DECAL_F32_ONE, TEST_DECAL_F32_ZERO);
    float half = TEST_DECAL_QUAD_SIZE * TEST_DECAL_F32_HALF;
    DecalPassInstance inst = {
        .world_position = vec3_zero(), .world_normal = norm, .tangent = tangent, .bitangent = bitangent,
        .size = TEST_DECAL_QUAD_SIZE, .alpha = TEST_DECAL_F32_ONE, .color = TEST_DECAL_WHITE_COLOR, .material_slot = U32_ZERO,
        .vertex_count = TEST_DECAL_POLY_VERTS
    };
    inst.world_vertices[INDEX_FIRST] = vec3_create(-half, -half, TEST_DECAL_F32_ZERO);
    inst.world_vertices[1U] = vec3_create(TEST_DECAL_CLIP_MAX_X, -half, TEST_DECAL_F32_ZERO);
    inst.world_vertices[2U] = vec3_create(TEST_DECAL_CLIP_MAX_X, half, TEST_DECAL_F32_ZERO);
    inst.world_vertices[3U] = vec3_create(-half, half, TEST_DECAL_F32_ZERO);
    inst.uvs[INDEX_FIRST] = vec2_create(TEST_DECAL_F32_ZERO, TEST_DECAL_F32_ZERO);
    inst.uvs[1U] = vec2_create(TEST_DECAL_CLIP_U_MAX, TEST_DECAL_F32_ZERO);
    inst.uvs[2U] = vec2_create(TEST_DECAL_CLIP_U_MAX, TEST_DECAL_F32_ONE);
    inst.uvs[3U] = vec2_create(TEST_DECAL_F32_ZERO, TEST_DECAL_F32_ONE);

    DecalPassContext base_ctx = {
        .device = &device, .pipeline = pipeline, .vertex_buffer = vb, .index_buffer = ib,
        .albedo = albedo_tex, .material_albedos = {albedo_tex}, .default_normal = flat_normal_tex,
        .sampler = sampler, .view_projection = mat4_identity(), .index_count = DECAL_PASS_MAX_POLY_INDICES,
        .normal_offset = TEST_DECAL_F32_ZERO
    };
    uint32_t pixels_flat[TEST_DECAL_ROI_PIXELS] = {0};
    uint32_t pixels_relief[TEST_DECAL_ROI_PIXELS] = {0};
    TEST_CHECK_OK(context, render_decal_roi_pass(
        context->allocator, &backend, &device, color_target, depth_target, &base_ctx, flat_normal_tex, &inst, pixels_flat));
    TEST_CHECK_OK(context, render_decal_roi_pass(
        context->allocator, &backend, &device, color_target, depth_target, &base_ctx, relief_normal_tex, &inst, pixels_relief));
    (void)check_roi_diff_and_hash(context, pixels_flat, pixels_relief, TEST_DECAL_MIN_DIFF_PIXELS, TEST_DECAL_MIN_DELTA);
    for (uint32_t y = TEST_DECAL_ROI_MIN_Y; y <= TEST_DECAL_ROI_MAX_Y; y += U32_ONE) {
        for (uint32_t x = TEST_DECAL_CLIP_CHECK_MIN_X; x <= TEST_DECAL_CLIP_CHECK_MAX_X; x += U32_ONE) {
            TEST_CHECK_U32_EQ(context, pixels_flat[y * TEST_DECAL_ROI_DIM + x] & TEST_DECAL_BYTE_MASK, U32_ZERO);
            TEST_CHECK_U32_EQ(context, pixels_relief[y * TEST_DECAL_ROI_DIM + x] & TEST_DECAL_BYTE_MASK, U32_ZERO);
        }
    }

    static const char *const norm_uris[TEST_DECAL_MAT_COUNT] = TEST_DECAL_NORM_URIS;
    uint32_t mat_hashes[TEST_DECAL_MAT_COUNT] = {0};
    DecalPassInstance oblique_inst = inst;
    oblique_inst.world_normal = vec3_create(TEST_DECAL_OBLIQUE_NX, TEST_DECAL_F32_ZERO, TEST_DECAL_OBLIQUE_NZ);
    oblique_inst.tangent = vec3_create(TEST_DECAL_OBLIQUE_NZ, TEST_DECAL_F32_ZERO, -TEST_DECAL_OBLIQUE_NX);
    uint32_t pixels_oblique_flat[TEST_DECAL_ROI_PIXELS] = {0};
    TEST_CHECK_OK(context, render_decal_roi_pass(
        context->allocator, &backend, &device, color_target, depth_target, &base_ctx, flat_normal_tex, &oblique_inst, pixels_oblique_flat));
    for (uint32_t m = U32_ZERO; m < TEST_DECAL_MAT_COUNT; m += U32_ONE) {
        RhiTextureHandle mat_norm = RHI_TEXTURE_HANDLE_INVALID;
        TEST_CHECK_OK(context, load_vfs_texture(context->allocator, &vfs, &device, norm_uris[m], &mat_norm));
        TEST_CHECK_OK(context, render_decal_roi_pass(
            context->allocator, &backend, &device, color_target, depth_target, &base_ctx, mat_norm, &inst, pixels_relief));
        mat_hashes[m] = check_roi_diff_and_hash(
            context, pixels_flat, pixels_relief, TEST_DECAL_MIN_MAT_DIFF_PIXELS, TEST_DECAL_MIN_MAT_DELTA);
        TEST_CHECK_OK(context, render_decal_roi_pass(
            context->allocator, &backend, &device, color_target, depth_target, &base_ctx, mat_norm, &oblique_inst, pixels_relief));
        (void)check_roi_diff_and_hash(
            context, pixels_oblique_flat, pixels_relief, TEST_DECAL_MIN_MAT_DIFF_PIXELS, TEST_DECAL_MIN_MAT_DELTA);
        TEST_CHECK_OK(context, rhi_device_wait_idle(&device));
        TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, mat_norm));
    }
    TEST_CHECK_TRUE(context, mat_hashes[U32_ZERO] != mat_hashes[U32_ONE]);
    TEST_CHECK_TRUE(context, mat_hashes[U32_ONE] != mat_hashes[U32_TWO]);
    TEST_CHECK_TRUE(context, mat_hashes[U32_ZERO] != mat_hashes[U32_TWO]);

    TEST_CHECK_OK(context, rhi_device_wait_idle(&device));
    TEST_CHECK_OK(context, rhi_device_destroy_buffer(&device, ib));
    TEST_CHECK_OK(context, rhi_device_destroy_buffer(&device, vb));
    TEST_CHECK_OK(context, rhi_device_destroy_sampler(&device, sampler));
    TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, relief_normal_tex));
    TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, flat_normal_tex));
    TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, albedo_tex));
    TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, depth_target));
    TEST_CHECK_OK(context, rhi_device_destroy_texture(&device, color_target));
    TEST_CHECK_OK(context, rhi_device_destroy_pipeline(&device, pipeline));
    TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
    TEST_CHECK_OK(context, sdl_gpu_device_cleanup(&backend));
    SDL_DestroyWindow(window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

void test_sdl_gpu_readback_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_SDL_READBACK_CASE, test_headless},
        {TEST_SDL_READBACK_DECAL_ROI_CASE, test_decal_normal_height_gpu_roi}
    };
    TestSuiteDesc suite = {TEST_SDL_READBACK_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
