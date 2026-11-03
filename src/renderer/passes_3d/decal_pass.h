#ifndef RENDERER_PASSES_3D_DECAL_PASS_H
#define RENDERER_PASSES_3D_DECAL_PASS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_impact_pool.h"
#include "math/mat4.h"
#include "renderer/passes_3d/decal_pass_defs.h"
#include "renderer/rhi/rhi_cmd_list.h"
#include "renderer/rhi/rhi_device.h"

typedef struct DecalPassContext {
    RhiDevice *device;
    RhiCmdList *commands;
    RhiPipelineHandle pipeline;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    RhiTextureHandle albedo;
    RhiSamplerHandle sampler;
    Mat4 view_projection;
    uint32_t index_count;
    float normal_offset;
} DecalPassContext;

ENGINE_NODISCARD EngineResult decal_pass_record(
    const DecalPassContext *context, const FpsImpactPool *pool);

#endif
