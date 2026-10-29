#include "renderer/backend_sdl_gpu/sdl_gpu_state_mapping.h"

EngineResult sdl_gpu_map_cull_mode(RhiCullMode cull, SDL_GPUCullMode *out_cull)
{
    if (out_cull == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (cull) {
    case RHI_CULL_MODE_NONE:
        *out_cull = SDL_GPU_CULLMODE_NONE;
        return ENGINE_RESULT_OK;
    case RHI_CULL_MODE_FRONT:
        *out_cull = SDL_GPU_CULLMODE_FRONT;
        return ENGINE_RESULT_OK;
    case RHI_CULL_MODE_BACK:
        *out_cull = SDL_GPU_CULLMODE_BACK;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_fill_mode(RhiFillMode fill, SDL_GPUFillMode *out_fill)
{
    if (out_fill == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (fill) {
    case RHI_FILL_MODE_SOLID:
        *out_fill = SDL_GPU_FILLMODE_FILL;
        return ENGINE_RESULT_OK;
    case RHI_FILL_MODE_WIREFRAME:
        *out_fill = SDL_GPU_FILLMODE_LINE;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_compare_op(RhiCompareOp op, SDL_GPUCompareOp *out_op)
{
    if (out_op == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (op) {
    case RHI_COMPARE_OP_NEVER:
        *out_op = SDL_GPU_COMPAREOP_NEVER;
        return ENGINE_RESULT_OK;
    case RHI_COMPARE_OP_LESS:
        *out_op = SDL_GPU_COMPAREOP_LESS;
        return ENGINE_RESULT_OK;
    case RHI_COMPARE_OP_EQUAL:
        *out_op = SDL_GPU_COMPAREOP_EQUAL;
        return ENGINE_RESULT_OK;
    case RHI_COMPARE_OP_LESS_OR_EQUAL:
        *out_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
        return ENGINE_RESULT_OK;
    case RHI_COMPARE_OP_GREATER:
        *out_op = SDL_GPU_COMPAREOP_GREATER;
        return ENGINE_RESULT_OK;
    case RHI_COMPARE_OP_NOT_EQUAL:
        *out_op = SDL_GPU_COMPAREOP_NOT_EQUAL;
        return ENGINE_RESULT_OK;
    case RHI_COMPARE_OP_GREATER_OR_EQUAL:
        *out_op = SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
        return ENGINE_RESULT_OK;
    case RHI_COMPARE_OP_ALWAYS:
        *out_op = SDL_GPU_COMPAREOP_ALWAYS;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_blend_factor(RhiBlendFactor factor, SDL_GPUBlendFactor *out_factor)
{
    if (out_factor == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (factor) {
    case RHI_BLEND_FACTOR_ZERO:
        *out_factor = SDL_GPU_BLENDFACTOR_ZERO;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_ONE:
        *out_factor = SDL_GPU_BLENDFACTOR_ONE;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_SRC_COLOR:
        *out_factor = SDL_GPU_BLENDFACTOR_SRC_COLOR;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_ONE_MINUS_SRC_COLOR:
        *out_factor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_SRC_ALPHA:
        *out_factor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA:
        *out_factor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_DST_COLOR:
        *out_factor = SDL_GPU_BLENDFACTOR_DST_COLOR;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_ONE_MINUS_DST_COLOR:
        *out_factor = SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_DST_ALPHA:
        *out_factor = SDL_GPU_BLENDFACTOR_DST_ALPHA;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_FACTOR_ONE_MINUS_DST_ALPHA:
        *out_factor = SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_blend_op(RhiBlendOp op, SDL_GPUBlendOp *out_op)
{
    if (out_op == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (op) {
    case RHI_BLEND_OP_ADD:
        *out_op = SDL_GPU_BLENDOP_ADD;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_OP_SUBTRACT:
        *out_op = SDL_GPU_BLENDOP_SUBTRACT;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_OP_REVERSE_SUBTRACT:
        *out_op = SDL_GPU_BLENDOP_REVERSE_SUBTRACT;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_OP_MIN:
        *out_op = SDL_GPU_BLENDOP_MIN;
        return ENGINE_RESULT_OK;
    case RHI_BLEND_OP_MAX:
        *out_op = SDL_GPU_BLENDOP_MAX;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_filter(RhiFilterMode filter, SDL_GPUFilter *out_filter)
{
    if (out_filter == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (filter) {
    case RHI_FILTER_MODE_NEAREST:
        *out_filter = SDL_GPU_FILTER_NEAREST;
        return ENGINE_RESULT_OK;
    case RHI_FILTER_MODE_LINEAR:
        *out_filter = SDL_GPU_FILTER_LINEAR;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_address_mode(RhiSamplerAddressMode mode, SDL_GPUSamplerAddressMode *out_mode)
{
    if (out_mode == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (mode) {
    case RHI_SAMPLER_ADDRESS_REPEAT:
        *out_mode = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        return ENGINE_RESULT_OK;
    case RHI_SAMPLER_ADDRESS_MIRRORED_REPEAT:
        *out_mode = SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT;
        return ENGINE_RESULT_OK;
    case RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE:
        *out_mode = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_load_op(RhiLoadOp op, SDL_GPULoadOp *out_op)
{
    if (out_op == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (op) {
    case RHI_LOAD_OP_LOAD:
        *out_op = SDL_GPU_LOADOP_LOAD;
        return ENGINE_RESULT_OK;
    case RHI_LOAD_OP_CLEAR:
        *out_op = SDL_GPU_LOADOP_CLEAR;
        return ENGINE_RESULT_OK;
    case RHI_LOAD_OP_DONT_CARE:
        *out_op = SDL_GPU_LOADOP_DONT_CARE;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}

EngineResult sdl_gpu_map_store_op(RhiStoreOp op, SDL_GPUStoreOp *out_op)
{
    if (out_op == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    switch (op) {
    case RHI_STORE_OP_STORE:
        *out_op = SDL_GPU_STOREOP_STORE;
        return ENGINE_RESULT_OK;
    case RHI_STORE_OP_DONT_CARE:
        *out_op = SDL_GPU_STOREOP_DONT_CARE;
        return ENGINE_RESULT_OK;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
}
