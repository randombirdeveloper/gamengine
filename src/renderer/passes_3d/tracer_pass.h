#ifndef RENDERER_PASSES_3D_TRACER_PASS_H
#define RENDERER_PASSES_3D_TRACER_PASS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_muzzle_effects.h"
#include "math/mat4.h"
#include "renderer/passes_3d/tracer_pass_defs.h"
#include "renderer/rhi/rhi_cmd_list.h"
#include "renderer/rhi/rhi_device.h"

typedef struct TracerPassContext {
    RhiDevice *device;
    RhiCmdList *commands;
    RhiPipelineHandle pipeline;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    RhiTextureHandle albedo;
    RhiSamplerHandle sampler;
    Mat4 view_projection;
    uint32_t index_count;
} TracerPassContext;

ENGINE_NODISCARD EngineResult tracer_pass_record(
    const TracerPassContext *context,
    const FpsMuzzleEffects *effects);

#endif
