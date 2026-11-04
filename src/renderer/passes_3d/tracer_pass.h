#ifndef RENDERER_PASSES_3D_TRACER_PASS_H
#define RENDERER_PASSES_3D_TRACER_PASS_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/mat4.h"
#include "math/vec3.h"
#include "renderer/passes_3d/tracer_pass_defs.h"
#include "renderer/rhi/rhi_cmd_list.h"
#include "renderer/rhi/rhi_device.h"

typedef struct TracerLineInstance {
    Vec3 origin;
    Vec3 end_point;
    float thickness;
    float alpha;
    uint32_t color;
} TracerLineInstance;

typedef struct BillboardCubeInstance {
    Vec3 position;
    float size;
    float alpha;
    uint32_t color;
} BillboardCubeInstance;

typedef struct TracerPassInstances {
    const TracerLineInstance *tracers;
    size_t tracer_count;
    const BillboardCubeInstance *flashes;
    size_t flash_count;
    const BillboardCubeInstance *particles;
    size_t particle_count;
} TracerPassInstances;

typedef struct TracerPassContext {
    RhiDevice *device;
    RhiCmdList *commands;
    RhiPipelineHandle pipeline;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
    RhiTextureHandle albedo;
    RhiTextureHandle flash_albedo;
    RhiSamplerHandle sampler;
    Mat4 view_projection;
    uint32_t index_count;
    Vec3 camera_position;
} TracerPassContext;

ENGINE_NODISCARD EngineResult tracer_pass_record(
    const TracerPassContext *context,
    const TracerPassInstances *instances);

#endif
