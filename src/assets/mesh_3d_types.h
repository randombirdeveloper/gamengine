#ifndef ASSETS_MESH_3D_TYPES_H
#define ASSETS_MESH_3D_TYPES_H

#include "assets/mesh_3d_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct AssetMesh3D {
    Allocator *allocator;
    Vertex3D *vertices;
    uint32_t *indices;
    uint32_t vertex_count;
    uint32_t index_count;
    Submesh3D submeshes[MESH_3D_MAX_SUBMESHES];
    uint32_t submesh_count;
    AABB3 total_bounds;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
} AssetMesh3D;

typedef struct AssetMaterial3D {
    Vec4 albedo_factor;
    float metallic_factor;
    float roughness_factor;
    Vec3 emissive_factor;
    bool alpha_cutout;
    float alpha_cutoff;
    RhiTextureHandle albedo_texture;
    RhiTextureHandle normal_texture;
    RhiTextureHandle metallic_roughness_texture;
    RhiTextureHandle emissive_texture;
} AssetMaterial3D;

typedef struct AssetCubemap {
    uint32_t face_resolution;
    uint32_t mip_levels;
    uint32_t format;
    RhiTextureHandle cubemap_texture;
} AssetCubemap;

ENGINE_NODISCARD EngineResult mesh_3d_init(
    AssetMesh3D *mesh,
    Allocator *allocator,
    uint32_t vertex_count,
    uint32_t index_count);

ENGINE_NODISCARD EngineResult mesh_3d_cleanup(AssetMesh3D *mesh);

ENGINE_NODISCARD EngineResult material_3d_init(AssetMaterial3D *mat);

ENGINE_NODISCARD EngineResult cubemap_init(AssetCubemap *cube, uint32_t face_resolution);

#endif
