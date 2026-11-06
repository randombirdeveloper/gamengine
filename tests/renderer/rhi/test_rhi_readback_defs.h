#ifndef TEST_RENDERER_RHI_READBACK_DEFS_H
#define TEST_RENDERER_RHI_READBACK_DEFS_H
#define TEST_READBACK_SUITE "renderer.rhi_readback"
#define TEST_READBACK_CASE "validated_synchronous_readback"
#define TEST_MOCK_TEXTURE_IO_SUITE "renderer.mock_rhi_texture_io"
#define TEST_MOCK_TEXTURE_IO_CASE "texture_guards_capacity_and_stale_handles"
#define TEST_SDL_READBACK_SUITE "renderer.sdl_gpu_readback"
#define TEST_SDL_READBACK_CASE "headless_readback_and_frame_guards"
#define TEST_SDL_READBACK_DECAL_ROI_CASE "decal_normal_height_and_clipped_polygon_gpu_roi"
#define TEST_READBACK_WIDTH 2U
#define TEST_READBACK_PIXELS 4U
#define TEST_DECAL_ROI_DIM 32U
#define TEST_DECAL_ROI_PIXELS 1024U
#define TEST_DECAL_TEX_DIM 16U
#define TEST_DECAL_TEX_HALF 8U
#define TEST_DECAL_TEX_PIXELS 256U
#define TEST_DECAL_UNIFORM_ALBEDO 0xFF808080U
#define TEST_DECAL_FLAT_NORMAL 0xFFFF7F7FU
#define TEST_DECAL_RIM_NORMAL_HEIGHT 0xFFABEEF0U
#define TEST_DECAL_CAVITY_NORMAL_HEIGHT 0x19AB1210U
#define TEST_DECAL_WHITE_COLOR 0xFFFFFFFFU
#define TEST_DECAL_CLIP_MAX_X 0.25f
#define TEST_DECAL_CLIP_EXT 1.0f
#define TEST_DECAL_CLIP_DEPTH 0.1f
#define TEST_DECAL_QUAD_SIZE 1.6f
#define TEST_DECAL_F32_ZERO 0.0f
#define TEST_DECAL_F32_ONE 1.0f
#define TEST_DECAL_F32_HALF 0.5f
#define TEST_DECAL_CLIP_U_MAX 0.65625f
#define TEST_DECAL_POLY_VERTS 4U
#define TEST_DECAL_CMD_CAP 64U
#define TEST_DECAL_VERTEX_SHADER "@shaders://spirv/fps_decal.vert.spv"
#define TEST_DECAL_FRAGMENT_SHADER "@shaders://spirv/fps_decal.frag.spv"
#define TEST_DECAL_ROI_MIN_X 4U
#define TEST_DECAL_ROI_MAX_X 19U
#define TEST_DECAL_CLIP_CHECK_MIN_X 23U
#define TEST_DECAL_CLIP_CHECK_MAX_X 30U
#define TEST_DECAL_ROI_MIN_Y 6U
#define TEST_DECAL_ROI_MAX_Y 25U
#define TEST_DECAL_BYTE_MASK 0xFFU
#define TEST_DECAL_MIN_DIFF_PIXELS 64U
#define TEST_DECAL_MIN_DELTA 12U
#define TEST_DECAL_MAT_COUNT 3U
#define TEST_DECAL_MIN_MAT_DIFF_PIXELS 16U
#define TEST_DECAL_MIN_MAT_DELTA 4U
#define TEST_DECAL_OBLIQUE_NX 0.7f
#define TEST_DECAL_OBLIQUE_NZ 0.71414284f
#define TEST_DECAL_HASH_BASIS 2166136261U
#define TEST_DECAL_HASH_PRIME 16777619U
#define TEST_DECAL_NORM_URIS { \
    "@assets://textures/fps_decal_concrete_norm.tex", \
    "@assets://textures/fps_decal_metal_norm.tex", \
    "@assets://textures/fps_decal_wood_norm.tex" \
}
#endif
