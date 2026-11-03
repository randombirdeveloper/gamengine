#ifndef ASSETS_SKELETAL_TYPES_H
#define ASSETS_SKELETAL_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "assets/mesh_3d_defs.h"
#include "math/aabb3.h"
#include "math/mat4.h"
#include "math/quat.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "math/vec4.h"
#include "memory/allocator.h"
#include "renderer/rhi/rhi_types.h"

#define SKELETON_MAGIC "SKEL0001"
#define SKELETON_MAGIC_LEN 8U
#define SKELETON_FORMAT_VERSION 1U
#define SKELETON_MAX_JOINTS 128U
#define SKELETON_MAX_SOCKETS 16U
#define SKELETON_NO_PARENT (-1)
#define SKELETON_MAX_NAME_BYTES 32U

#define SKINNED_MESH_MAGIC "SKMS0001"
#define SKINNED_MESH_MAGIC_LEN 8U
#define SKINNED_MESH_FORMAT_VERSION 1U
#define SKINNED_MESH_MAX_INFLUENCES 4U
#define SKINNED_MESH_MAX_SUBMESHES 32U

#define SKELETAL_CLIP_MAGIC "SACL0001"
#define SKELETAL_CLIP_MAGIC_LEN 8U
#define SKELETAL_CLIP_FORMAT_VERSION 1U
#define SKELETAL_CLIP_MAX_TRACKS 128U
#define SKELETAL_CLIP_MAX_MARKERS 32U

typedef struct SkelJoint {
    char name[SKELETON_MAX_NAME_BYTES];
    int32_t parent_index;
    Mat4 inverse_bind_matrix;
} SkelJoint;

typedef struct SkelSocket {
    char name[SKELETON_MAX_NAME_BYTES];
    uint32_t joint_index;
    Mat4 relative_transform;
} SkelSocket;

typedef struct AssetSkeleton {
    Allocator *allocator;
    SkelJoint *joints;
    uint32_t joint_count;
    SkelSocket *sockets;
    uint32_t socket_count;
} AssetSkeleton;

typedef struct SkinnedVertex {
    Vec3 position;
    Vec3 normal;
    Vec2 uv;
    uint8_t joint_indices[SKINNED_MESH_MAX_INFLUENCES];
    float joint_weights[SKINNED_MESH_MAX_INFLUENCES];
} SkinnedVertex;

typedef struct AssetSkinnedMesh {
    Allocator *allocator;
    SkinnedVertex *vertices;
    uint32_t *indices;
    uint32_t vertex_count;
    uint32_t index_count;
    Submesh3D submeshes[SKINNED_MESH_MAX_SUBMESHES];
    uint32_t submesh_count;
    AABB3 total_bounds;
    RhiBufferHandle vertex_buffer;
    RhiBufferHandle index_buffer;
} AssetSkinnedMesh;

typedef struct SkeletalKeyframe {
    float time_seconds;
    Vec3 position;
    Quat rotation;
    Vec3 scale;
} SkeletalKeyframe;

typedef struct SkeletalJointTrack {
    uint32_t joint_index;
    uint32_t keyframe_count;
    SkeletalKeyframe *keyframes;
} SkeletalJointTrack;

typedef struct SkeletalMarker {
    char name[SKELETON_MAX_NAME_BYTES];
    uint32_t event_id;
    float time_seconds;
} SkeletalMarker;

typedef struct AssetSkeletalClip {
    Allocator *allocator;
    char name[SKELETON_MAX_NAME_BYTES];
    float duration_seconds;
    uint32_t track_count;
    SkeletalJointTrack *tracks;
    uint32_t marker_count;
    SkeletalMarker *markers;
} AssetSkeletalClip;

#endif
