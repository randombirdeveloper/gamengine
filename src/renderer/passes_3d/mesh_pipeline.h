#ifndef RENDERER_MESH_PIPELINE_H
#define RENDERER_MESH_PIPELINE_H

#include "renderer/rhi/rhi_device.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult mesh_pipeline_create(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, bool overlay, RhiPipelineHandle *out_pipeline);

ENGINE_NODISCARD EngineResult mesh_pipeline_create_effects(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline);

ENGINE_NODISCARD EngineResult mesh_pipeline_create_alpha_effects(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline);

ENGINE_NODISCARD EngineResult mesh_pipeline_create_decals(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline);

ENGINE_NODISCARD EngineResult mesh_pipeline_create_skinned(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, bool overlay, RhiPipelineHandle *out_pipeline);

ENGINE_NODISCARD EngineResult mesh_pipeline_create_ui(
    RhiDevice *device, Allocator *allocator, VfsContext *vfs,
    StringView vertex_uri, StringView fragment_uri, RhiPipelineHandle *out_pipeline);

#endif
