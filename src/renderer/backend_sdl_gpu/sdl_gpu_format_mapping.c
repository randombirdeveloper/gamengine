#include "renderer/backend_sdl_gpu/sdl_gpu_format_mapping.h"
#include <string.h>

EngineResult sdl_gpu_map_texture_format(RhiTextureFormat format, SDL_GPUTextureFormat *out_format)
{
    if (out_format == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (format) {
    case RHI_TEXTURE_FORMAT_RGBA8_UNORM:
        *out_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_RGBA8_SRGB:
        *out_format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_BGRA8_UNORM:
        *out_format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_R8_UNORM:
        *out_format = SDL_GPU_TEXTUREFORMAT_R8_UNORM;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_RG8_UNORM:
        *out_format = SDL_GPU_TEXTUREFORMAT_R8G8_UNORM;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_RGBA16_FLOAT:
        *out_format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_RGBA32_FLOAT:
        *out_format = SDL_GPU_TEXTUREFORMAT_R32G32B32A32_FLOAT;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_D32_FLOAT:
        *out_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_D24_UNORM_S8_UINT:
        *out_format = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
        return ENGINE_RESULT_OK;
    case RHI_TEXTURE_FORMAT_D16_UNORM:
        *out_format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_vertex_format(RhiVertexFormat format, SDL_GPUVertexElementFormat *out_format)
{
    if (out_format == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (format) {
    case RHI_VERTEX_FORMAT_FLOAT:
        *out_format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
        return ENGINE_RESULT_OK;
    case RHI_VERTEX_FORMAT_FLOAT2:
        *out_format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        return ENGINE_RESULT_OK;
    case RHI_VERTEX_FORMAT_FLOAT3:
        *out_format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        return ENGINE_RESULT_OK;
    case RHI_VERTEX_FORMAT_FLOAT4:
        *out_format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        return ENGINE_RESULT_OK;
    case RHI_VERTEX_FORMAT_UBYTE4_NORM:
        *out_format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
        return ENGINE_RESULT_OK;
    case RHI_VERTEX_FORMAT_UBYTE4:
        *out_format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4;
        return ENGINE_RESULT_OK;
    case RHI_VERTEX_FORMAT_SHORT2:
        *out_format = SDL_GPU_VERTEXELEMENTFORMAT_SHORT2;
        return ENGINE_RESULT_OK;
    case RHI_VERTEX_FORMAT_SHORT4:
        *out_format = SDL_GPU_VERTEXELEMENTFORMAT_SHORT4;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_primitive_topology(RhiPrimitiveTopology topology, SDL_GPUPrimitiveType *out_type)
{
    if (out_type == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (topology) {
    case RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST:
        *out_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        return ENGINE_RESULT_OK;
    case RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP:
        *out_type = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
        return ENGINE_RESULT_OK;
    case RHI_PRIMITIVE_TOPOLOGY_LINE_LIST:
        *out_type = SDL_GPU_PRIMITIVETYPE_LINELIST;
        return ENGINE_RESULT_OK;
    case RHI_PRIMITIVE_TOPOLOGY_LINE_STRIP:
        *out_type = SDL_GPU_PRIMITIVETYPE_LINESTRIP;
        return ENGINE_RESULT_OK;
    case RHI_PRIMITIVE_TOPOLOGY_POINT_LIST:
        *out_type = SDL_GPU_PRIMITIVETYPE_POINTLIST;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_present_mode(const char *mode_name, SDL_GPUPresentMode *out_mode)
{
    if (mode_name == NULL || out_mode == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (strcmp(mode_name, SDL_GPU_SWAPCHAIN_MODE_VSYNC) == SDL_GPU_BYTE_ZERO) {
        *out_mode = SDL_GPU_PRESENTMODE_VSYNC;
        return ENGINE_RESULT_OK;
    }
    if (strcmp(mode_name, SDL_GPU_SWAPCHAIN_MODE_IMMEDIATE) == SDL_GPU_BYTE_ZERO) {
        *out_mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
        return ENGINE_RESULT_OK;
    }
    if (strcmp(mode_name, SDL_GPU_SWAPCHAIN_MODE_MAILBOX) == SDL_GPU_BYTE_ZERO) {
        *out_mode = SDL_GPU_PRESENTMODE_MAILBOX;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
}
