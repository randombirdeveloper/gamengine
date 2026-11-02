#ifndef RENDERER_RHI_RHI_TYPES_H
#define RENDERER_RHI_RHI_TYPES_H

#include "core/compiler_attributes.h"
#include "renderer/rhi/rhi_defs.h"

typedef struct RhiViewport {
    float x;
    float y;
    float width;
    float height;
    float min_depth;
    float max_depth;
} RhiViewport;

typedef struct RhiScissorRect {
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
} RhiScissorRect;

typedef struct RhiBufferDesc {
    size_t size_bytes;
    uint32_t usage_flags;
} RhiBufferDesc;

typedef struct RhiTextureDesc {
    RhiTextureDimension dimension;
    RhiTextureFormat format;
    uint32_t width;
    uint32_t height;
    uint32_t layer_count;
    uint32_t mip_levels;
    uint32_t sample_count;
    uint32_t usage_flags;
} RhiTextureDesc;

typedef struct RhiSamplerDesc {
    RhiFilterMode min_filter;
    RhiFilterMode mag_filter;
    RhiFilterMode mipmap_mode;
    RhiSamplerAddressMode address_u;
    RhiSamplerAddressMode address_v;
    RhiSamplerAddressMode address_w;
    float max_anisotropy;
} RhiSamplerDesc;

typedef struct RhiShaderDesc {
    RhiShaderStage stage;
    RhiShaderFormat format;
    const uint8_t *bytecode;
    size_t bytecode_size;
    const char *entrypoint;
    uint32_t uniform_buffer_count;
    uint32_t sampler_count;
} RhiShaderDesc;

typedef struct RhiVertexAttribute {
    uint32_t location;
    uint32_t buffer_slot;
    RhiVertexFormat format;
    uint32_t offset_bytes;
} RhiVertexAttribute;

typedef struct RhiVertexBufferLayout {
    uint32_t slot;
    uint32_t stride_bytes;
    RhiVertexStepRate step_rate;
} RhiVertexBufferLayout;

typedef struct RhiVertexLayoutDesc {
    RhiVertexAttribute attributes[RHI_MAX_VERTEX_ATTRIBUTES];
    uint32_t attribute_count;
    RhiVertexBufferLayout bindings[RHI_MAX_VERTEX_BUFFER_SLOTS];
    uint32_t binding_count;
} RhiVertexLayoutDesc;

typedef struct RhiRasterizerState {
    RhiCullMode cull_mode;
    RhiFillMode fill_mode;
    float depth_bias;
    float slope_scaled_depth_bias;
} RhiRasterizerState;

typedef struct RhiDepthStencilState {
    bool depth_test_enable;
    bool depth_write_enable;
    RhiCompareOp depth_compare_op;
} RhiDepthStencilState;

typedef struct RhiColorBlendAttachment {
    bool blend_enable;
    RhiBlendFactor src_color_factor;
    RhiBlendFactor dst_color_factor;
    RhiBlendOp color_op;
    RhiBlendFactor src_alpha_factor;
    RhiBlendFactor dst_alpha_factor;
    RhiBlendOp alpha_op;
    uint32_t color_write_mask;
} RhiColorBlendAttachment;

typedef struct RhiGraphicsPipelineDesc {
    RhiShaderHandle shader_vertex;
    RhiShaderHandle shader_fragment;
    RhiVertexLayoutDesc vertex_layout;
    RhiPrimitiveTopology topology;
    RhiRasterizerState rasterizer;
    RhiDepthStencilState depth_stencil;
    RhiColorBlendAttachment blend_attachments[RHI_MAX_COLOR_ATTACHMENTS];
    uint32_t attachment_count;
} RhiGraphicsPipelineDesc;

typedef struct RhiColorAttachment {
    RhiTextureHandle texture;
    RhiLoadOp load_op;
    RhiStoreOp store_op;
    RhiColor clear_color;
} RhiColorAttachment;

typedef struct RhiDepthStencilAttachment {
    RhiTextureHandle texture;
    RhiLoadOp load_op;
    RhiStoreOp store_op;
    float clear_depth;
    uint8_t clear_stencil;
} RhiDepthStencilAttachment;

typedef struct RhiRenderPassDesc {
    RhiColorAttachment color_attachments[RHI_MAX_COLOR_ATTACHMENTS];
    uint32_t color_attachment_count;
    RhiDepthStencilAttachment depth_stencil_attachment;
    bool has_depth_stencil;
} RhiRenderPassDesc;

ENGINE_NODISCARD EngineResult rhi_buffer_desc_validate(const RhiBufferDesc *desc);
ENGINE_NODISCARD EngineResult rhi_texture_desc_validate(const RhiTextureDesc *desc);
ENGINE_NODISCARD EngineResult rhi_sampler_desc_validate(const RhiSamplerDesc *desc);
ENGINE_NODISCARD EngineResult rhi_shader_desc_validate(const RhiShaderDesc *desc);
ENGINE_NODISCARD EngineResult rhi_vertex_layout_desc_validate(const RhiVertexLayoutDesc *desc);
ENGINE_NODISCARD EngineResult rhi_pipeline_desc_validate(const RhiGraphicsPipelineDesc *desc);
ENGINE_NODISCARD EngineResult rhi_render_pass_desc_validate(const RhiRenderPassDesc *desc);

#endif
