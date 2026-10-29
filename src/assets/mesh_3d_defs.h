#ifndef ASSETS_MESH_3D_DEFS_H
#define ASSETS_MESH_3D_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "math/aabb3.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "math/vec4.h"
#include "renderer/rhi/rhi_types.h"

#define MESH_3D_MAGIC "MESH3D01"
#define MESH_3D_MAGIC_LEN 8U
#define MESH_3D_FORMAT_VERSION 1U
#define MESH_3D_MAX_SUBMESHES 32U

#define MATERIAL_3D_MAGIC "MAT3D001"
#define MATERIAL_3D_MAGIC_LEN 8U
#define MATERIAL_3D_FORMAT_VERSION 1U

#define CUBEMAP_MAGIC "CUBEMP01"
#define CUBEMAP_MAGIC_LEN 8U
#define CUBEMAP_FORMAT_VERSION 1U
#define CUBEMAP_FACE_COUNT 6U

#define MESH_3D_U32_ZERO 0U
#define MESH_3D_U32_ONE 1U
#define MESH_3D_FLOAT_ZERO 0.0f
#define MESH_3D_FLOAT_ONE 1.0f
#define MESH_3D_DEFAULT_CUTOFF 0.5f

typedef struct Vertex3D {
    Vec3 position;
    Vec3 normal;
    Vec4 tangent;
    Vec2 uv0;
} Vertex3D;

typedef struct Submesh3D {
    uint32_t first_index;
    uint32_t index_count;
    uint32_t material_slot;
    AABB3 local_bounds;
} Submesh3D;

typedef struct Mesh3DHeaderDisk {
    char magic[MESH_3D_MAGIC_LEN];
    uint32_t version;
    uint32_t vertex_count;
    uint32_t index_count;
    uint32_t submesh_count;
    AABB3 total_bounds;
} Mesh3DHeaderDisk;

typedef struct Material3DHeaderDisk {
    char magic[MATERIAL_3D_MAGIC_LEN];
    uint32_t version;
    Vec4 albedo_factor;
    float metallic_factor;
    float roughness_factor;
    Vec3 emissive_factor;
    uint32_t alpha_cutout;
    float alpha_cutoff;
} Material3DHeaderDisk;

typedef struct CubemapHeaderDisk {
    char magic[CUBEMAP_MAGIC_LEN];
    uint32_t version;
    uint32_t face_resolution;
    uint32_t mip_levels;
    uint32_t format;
} CubemapHeaderDisk;

#endif
