#ifndef SCENE_SCENE_DEFS_H
#define SCENE_SCENE_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include "ecs/ecs_defs.h"
#include "math/math_defs.h"

#define SCENE_MAGIC "SCENEFMT"
#define SCENE_MAGIC_LEN (8U)
#define SCENE_FORMAT_VERSION (1U)

#define SCENE_MAX_REGISTERED_COMPONENTS (128U)
#define SCENE_MAX_FIELDS_PER_COMPONENT (32U)
#define SCENE_MAX_HIERARCHY_DEPTH (64U)
#define SCENE_MAX_NAME_LENGTH (64U)
#define SCENE_MAX_TYPE_NAME_LENGTH (32U)
#define SCENE_MAX_FIELD_NAME_LENGTH (32U)

#define SCENE_LOCAL_ID_INVALID (0xFFFFFFFFU)

#define SCENE_INDEX_ZERO (0U)
#define SCENE_INDEX_ONE (1U)
#define SCENE_COUNT_ZERO (0U)
#define SCENE_COUNT_ONE (1U)
#define SCENE_DEPTH_ROOT (0U)
#define SCENE_STEP_ONE (1U)

#define SCENE_BYTE_ZERO (0)
#define SCENE_STR_EQUAL (0)
#define SCENE_MEMCMP_EQUAL (0)
#define SCENE_SCRATCH_PAYLOAD_SIZE (512U)
#define SCENE_HIER_QUERY_COUNT (3U)
#define SCENE_ROOT_QUERY_COUNT (2U)
#define SCENE_EXCLUDES_COUNT (1U)
#define SCENE_U32_PAIR (2U)

#define SCENE_DEFAULT_BUFFER_CAPACITY (4096U)
#define SCENE_BUFFER_GROWTH_FACTOR (2U)
#define SCENE_SCRATCH_ALIGNMENT (16U)

#define SCENE_COMPONENT_HIERARCHY_NAME "HierarchyComponent"
#define SCENE_COMPONENT_TRANSFORM3D_NAME "Transform3D"
#define SCENE_COMPONENT_WORLD_TRANSFORM_NAME "WorldTransform"

typedef enum PropertyFieldKind {
    PROPERTY_FIELD_BOOL = 1,
    PROPERTY_FIELD_INT32 = 2,
    PROPERTY_FIELD_UINT32 = 3,
    PROPERTY_FIELD_FLOAT32 = 4,
    PROPERTY_FIELD_VEC2 = 5,
    PROPERTY_FIELD_VEC3 = 6,
    PROPERTY_FIELD_VEC4 = 7,
    PROPERTY_FIELD_QUAT = 8,
    PROPERTY_FIELD_STRING_ID = 9,
    PROPERTY_FIELD_ASSET_ID = 10,
    PROPERTY_FIELD_ENTITY_REF = 11
} PropertyFieldKind;

typedef struct HierarchyComponent {
    EntityId parent;
    EntityId first_child;
    EntityId next_sibling;
    uint32_t depth_level;
} HierarchyComponent;

typedef struct WorldTransform {
    Mat4 matrix;
} WorldTransform;

typedef struct PropertyFieldDesc {
    const char *field_name;
    PropertyFieldKind field_kind;
    size_t byte_offset;
    size_t byte_size;
} PropertyFieldDesc;

typedef struct ComponentReflectionDesc {
    const char *component_type_name;
    uint32_t schema_version;
    size_t component_size_bytes;
    size_t component_alignment_bytes;
    const PropertyFieldDesc *fields;
    size_t field_count;
} ComponentReflectionDesc;

typedef struct SceneHeader {
    char magic[SCENE_MAGIC_LEN];
    uint32_t version;
    char scene_name[SCENE_MAX_NAME_LENGTH];
    uint32_t entity_count;
} SceneHeader;

static inline void scene_string_copy(char *dest, size_t dest_capacity, const char *src)
{
    if (dest == NULL || dest_capacity == SCENE_COUNT_ZERO) {
        return;
    }
    size_t i = SCENE_INDEX_ZERO;
    if (src != NULL) {
        while (i + SCENE_INDEX_ONE < dest_capacity && src[i] != '\0') {
            dest[i] = src[i];
            i += SCENE_STEP_ONE;
        }
    }
    dest[i] = '\0';
}

#endif
