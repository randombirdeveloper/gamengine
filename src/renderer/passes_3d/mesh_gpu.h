#ifndef RENDERER_MESH_GPU_H
#define RENDERER_MESH_GPU_H

#include "assets/mesh_3d_types.h"
#include "renderer/rhi/rhi_device.h"

struct AssetSkinnedMesh;

typedef struct MeshGpu {
    RhiBufferHandle vertices;
    RhiBufferHandle indices;
    uint32_t index_count;
    AABB3 bounds;
    Submesh3D submeshes[MESH_3D_MAX_SUBMESHES];
    uint32_t submesh_count;
} MeshGpu;

ENGINE_NODISCARD EngineResult mesh_gpu_upload(RhiDevice *device, const AssetMesh3D *source, MeshGpu *out_mesh);
ENGINE_NODISCARD EngineResult skinned_mesh_gpu_upload(RhiDevice *device, const struct AssetSkinnedMesh *source, MeshGpu *out_mesh);
EngineResult mesh_gpu_release(RhiDevice *device, MeshGpu *mesh);

#endif
