#ifndef RENDERER_RHI_RHI_DEFS_H
#define RENDERER_RHI_RHI_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"

#define RHI_MAX_COLOR_ATTACHMENTS (4U)
#define RHI_MAX_VERTEX_ATTRIBUTES (16U)
#define RHI_MAX_VERTEX_BUFFER_SLOTS (4U)
#define RHI_MAX_TEXTURE_BINDINGS (16U)
#define RHI_MAX_SAMPLER_BINDINGS (8U)
#define RHI_MAX_UNIFORM_BUFFERS (4U)
#define RHI_MAX_PUSH_UNIFORM_BYTES 4352U
#define RHI_MAX_MIP_LEVELS (16U)
#define RHI_MAX_RECORDED_COMMANDS (2048U)
#define RHI_MAX_RESOURCES (1024U)

#define RHI_INVALID_INDEX ((uint32_t)0xFFFFFFFFU)
#define RHI_DEFAULT_GENERATION (1U)
#define RHI_COUNT_ZERO (0U)
#define RHI_COUNT_ONE (1U)
#define RHI_INDEX_ZERO (0U)
#define RHI_INDEX_STEP (1U)
#define RHI_CAPACITY_GROWTH_FACTOR (2U)
#define RHI_BYTE_ZERO (0)
#define RHI_FLOAT_ZERO (0.0f)
#define RHI_FLOAT_ONE (1.0f)
#define RHI_DEFAULT_MIN_DEPTH (0.0f)
#define RHI_DEFAULT_MAX_DEPTH (1.0f)

#define RHI_TEXTURE_USAGE_SAMPLING (1U << 0)
#define RHI_TEXTURE_USAGE_COLOR_TARGET (1U << 1)
#define RHI_TEXTURE_USAGE_DEPTH_STENCIL_TARGET (1U << 2)

#define RHI_BUFFER_USAGE_VERTEX (1U << 0)
#define RHI_BUFFER_USAGE_INDEX (1U << 1)
#define RHI_BUFFER_USAGE_UNIFORM (1U << 2)
#define RHI_BUFFER_USAGE_TRANSFER_SRC (1U << 3)
#define RHI_BUFFER_USAGE_TRANSFER_DST (1U << 4)

#define RHI_COLOR_WRITE_MASK_NONE (0U)
#define RHI_COLOR_WRITE_MASK_RED (1U << 0)
#define RHI_COLOR_WRITE_MASK_GREEN (1U << 1)
#define RHI_COLOR_WRITE_MASK_BLUE (1U << 2)
#define RHI_COLOR_WRITE_MASK_ALPHA (1U << 3)
#define RHI_COLOR_WRITE_MASK_ALL (0xFU)

typedef enum RhiTextureFormat {
    RHI_TEXTURE_FORMAT_UNKNOWN = 0,
    RHI_TEXTURE_FORMAT_RGBA8_UNORM = 1,
    RHI_TEXTURE_FORMAT_RGBA8_SRGB = 2,
    RHI_TEXTURE_FORMAT_BGRA8_UNORM = 3,
    RHI_TEXTURE_FORMAT_R8_UNORM = 4,
    RHI_TEXTURE_FORMAT_RG8_UNORM = 5,
    RHI_TEXTURE_FORMAT_RGBA16_FLOAT = 6,
    RHI_TEXTURE_FORMAT_RGBA32_FLOAT = 7,
    RHI_TEXTURE_FORMAT_D32_FLOAT = 8,
    RHI_TEXTURE_FORMAT_D24_UNORM_S8_UINT = 9,
    RHI_TEXTURE_FORMAT_D16_UNORM = 10,
    RHI_TEXTURE_FORMAT_COUNT = 11
} RhiTextureFormat;

typedef enum RhiTextureDimension {
    RHI_TEXTURE_DIMENSION_2D = 1,
    RHI_TEXTURE_DIMENSION_2D_ARRAY = 2,
    RHI_TEXTURE_DIMENSION_CUBE = 3,
    RHI_TEXTURE_DIMENSION_3D = 4
} RhiTextureDimension;

typedef enum RhiPrimitiveTopology {
    RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST = 0,
    RHI_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP = 1,
    RHI_PRIMITIVE_TOPOLOGY_LINE_LIST = 2,
    RHI_PRIMITIVE_TOPOLOGY_LINE_STRIP = 3,
    RHI_PRIMITIVE_TOPOLOGY_POINT_LIST = 4
} RhiPrimitiveTopology;

typedef enum RhiVertexFormat {
    RHI_VERTEX_FORMAT_FLOAT = 1,
    RHI_VERTEX_FORMAT_FLOAT2 = 2,
    RHI_VERTEX_FORMAT_FLOAT3 = 3,
    RHI_VERTEX_FORMAT_FLOAT4 = 4,
    RHI_VERTEX_FORMAT_UBYTE4_NORM = 5,
    RHI_VERTEX_FORMAT_SHORT2 = 6,
    RHI_VERTEX_FORMAT_SHORT4 = 7,
    RHI_VERTEX_FORMAT_UBYTE4 = 8
} RhiVertexFormat;

typedef enum RhiVertexStepRate {
    RHI_VERTEX_STEP_PER_VERTEX = 0,
    RHI_VERTEX_STEP_PER_INSTANCE = 1
} RhiVertexStepRate;

typedef enum RhiCompareOp {
    RHI_COMPARE_OP_NEVER = 0,
    RHI_COMPARE_OP_LESS = 1,
    RHI_COMPARE_OP_EQUAL = 2,
    RHI_COMPARE_OP_LESS_OR_EQUAL = 3,
    RHI_COMPARE_OP_GREATER = 4,
    RHI_COMPARE_OP_NOT_EQUAL = 5,
    RHI_COMPARE_OP_GREATER_OR_EQUAL = 6,
    RHI_COMPARE_OP_ALWAYS = 7
} RhiCompareOp;

typedef enum RhiCullMode {
    RHI_CULL_MODE_NONE = 0,
    RHI_CULL_MODE_FRONT = 1,
    RHI_CULL_MODE_BACK = 2
} RhiCullMode;

typedef enum RhiFillMode {
    RHI_FILL_MODE_SOLID = 0,
    RHI_FILL_MODE_WIREFRAME = 1
} RhiFillMode;

typedef enum RhiBlendFactor {
    RHI_BLEND_FACTOR_ZERO = 0,
    RHI_BLEND_FACTOR_ONE = 1,
    RHI_BLEND_FACTOR_SRC_COLOR = 2,
    RHI_BLEND_FACTOR_ONE_MINUS_SRC_COLOR = 3,
    RHI_BLEND_FACTOR_SRC_ALPHA = 4,
    RHI_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA = 5,
    RHI_BLEND_FACTOR_DST_COLOR = 6,
    RHI_BLEND_FACTOR_ONE_MINUS_DST_COLOR = 7,
    RHI_BLEND_FACTOR_DST_ALPHA = 8,
    RHI_BLEND_FACTOR_ONE_MINUS_DST_ALPHA = 9
} RhiBlendFactor;

typedef enum RhiBlendOp {
    RHI_BLEND_OP_ADD = 0,
    RHI_BLEND_OP_SUBTRACT = 1,
    RHI_BLEND_OP_REVERSE_SUBTRACT = 2,
    RHI_BLEND_OP_MIN = 3,
    RHI_BLEND_OP_MAX = 4
} RhiBlendOp;

typedef enum RhiFilterMode {
    RHI_FILTER_MODE_NEAREST = 0,
    RHI_FILTER_MODE_LINEAR = 1
} RhiFilterMode;

typedef enum RhiSamplerAddressMode {
    RHI_SAMPLER_ADDRESS_REPEAT = 0,
    RHI_SAMPLER_ADDRESS_MIRRORED_REPEAT = 1,
    RHI_SAMPLER_ADDRESS_CLAMP_TO_EDGE = 2
} RhiSamplerAddressMode;

typedef enum RhiShaderStage {
    RHI_SHADER_STAGE_VERTEX = 1,
    RHI_SHADER_STAGE_FRAGMENT = 2,
    RHI_SHADER_STAGE_COMPUTE = 3
} RhiShaderStage;

typedef enum RhiShaderFormat {
    RHI_SHADER_FORMAT_SPIRV = (1U << 0),
    RHI_SHADER_FORMAT_DXIL = (1U << 1),
    RHI_SHADER_FORMAT_MSL = (1U << 2)
} RhiShaderFormat;

typedef enum RhiLoadOp {
    RHI_LOAD_OP_LOAD = 0,
    RHI_LOAD_OP_CLEAR = 1,
    RHI_LOAD_OP_DONT_CARE = 2
} RhiLoadOp;

typedef enum RhiStoreOp {
    RHI_STORE_OP_STORE = 0,
    RHI_STORE_OP_DONT_CARE = 1
} RhiStoreOp;

typedef enum RhiIndexElementSize {
    RHI_INDEX_16BIT = 0,
    RHI_INDEX_32BIT = 1
} RhiIndexElementSize;

typedef enum RhiPresentMode {
    RHI_PRESENT_MODE_VSYNC = 0,
    RHI_PRESENT_MODE_IMMEDIATE = 1,
    RHI_PRESENT_MODE_MAILBOX = 2
} RhiPresentMode;

typedef struct RhiFrameInfo {
    uint32_t width;
    uint32_t height;
    uint64_t frame_index;
    RhiPresentMode present_mode;
    bool is_renderable;
} RhiFrameInfo;

typedef struct RhiColor {
    float r;
    float g;
    float b;
    float a;
} RhiColor;

typedef struct RhiBufferHandle {
    uint32_t slot_index;
    uint32_t generation;
} RhiBufferHandle;

typedef struct RhiTextureHandle {
    uint32_t slot_index;
    uint32_t generation;
} RhiTextureHandle;

typedef struct RhiSamplerHandle {
    uint32_t slot_index;
    uint32_t generation;
} RhiSamplerHandle;

typedef struct RhiShaderHandle {
    uint32_t slot_index;
    uint32_t generation;
} RhiShaderHandle;

typedef struct RhiPipelineHandle {
    uint32_t slot_index;
    uint32_t generation;
} RhiPipelineHandle;

#define RHI_BUFFER_HANDLE_INVALID ((RhiBufferHandle){ RHI_INVALID_INDEX, 0U })
#define RHI_TEXTURE_HANDLE_INVALID ((RhiTextureHandle){ RHI_INVALID_INDEX, 0U })
#define RHI_SAMPLER_HANDLE_INVALID ((RhiSamplerHandle){ RHI_INVALID_INDEX, 0U })
#define RHI_SHADER_HANDLE_INVALID ((RhiShaderHandle){ RHI_INVALID_INDEX, 0U })
#define RHI_PIPELINE_HANDLE_INVALID ((RhiPipelineHandle){ RHI_INVALID_INDEX, 0U })

static inline bool rhi_buffer_handle_is_valid(RhiBufferHandle h)
{
    return h.slot_index != RHI_INVALID_INDEX && h.generation != 0U;
}

static inline bool rhi_texture_handle_is_valid(RhiTextureHandle h)
{
    return h.slot_index != RHI_INVALID_INDEX && h.generation != 0U;
}

static inline bool rhi_sampler_handle_is_valid(RhiSamplerHandle h)
{
    return h.slot_index != RHI_INVALID_INDEX && h.generation != 0U;
}

static inline bool rhi_shader_handle_is_valid(RhiShaderHandle h)
{
    return h.slot_index != RHI_INVALID_INDEX && h.generation != 0U;
}

static inline bool rhi_pipeline_handle_is_valid(RhiPipelineHandle h)
{
    return h.slot_index != RHI_INVALID_INDEX && h.generation != 0U;
}

#endif
