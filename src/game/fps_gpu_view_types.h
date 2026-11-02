#ifndef GAME_FPS_GPU_VIEW_TYPES_H
#define GAME_FPS_GPU_VIEW_TYPES_H

#include "game/fps_gpu_view.h"
#include "game/fps_gpu_view_defs.h"
#include "game/fps_render_settings.h"
#include "renderer/passes_3d/mesh_gpu.h"
#include "math/mat4.h"

struct FpsGpuView {
    Allocator *allocator;
    RhiDevice *device;
    RhiCmdList commands;
    RhiPipelineHandle pipeline;
    RhiPipelineHandle hud_pipeline;
    RhiTextureHandle depth;
    RhiTextureHandle hud;
    RhiSamplerHandle sampler;
    MeshGpu meshes[FPS_GPU_MESH_COUNT];
    uint32_t *hud_pixels;
    uint32_t width;
    uint32_t height;
    Mat4 view_projection;
    FpsRenderSettings settings;
};

typedef struct FpsGpuObjectUniforms {
    Mat4 view_projection;
    Mat4 model;
    Vec4 tint;
} FpsGpuObjectUniforms;

#endif
