#ifndef HOST_HOST_ENTITY_H
#define HOST_HOST_ENTITY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "host/engine_host.h"
#include "host/host_defs.h"

typedef struct HostTransformData {
    float pos_x;
    float pos_y;
    float pos_z;
    float rot_x;
    float rot_y;
    float rot_z;
    float rot_w;
    float scale_x;
    float scale_y;
    float scale_z;
} HostTransformData;

ENGINE_API ENGINE_NODISCARD EngineResult host_entity_create(
    EngineHost *host,
    uint64_t *out_entity_handle);

ENGINE_API ENGINE_NODISCARD EngineResult host_entity_destroy(
    EngineHost *host,
    uint64_t entity_handle);

ENGINE_API bool host_entity_is_alive(
    const EngineHost *host,
    uint64_t entity_handle);

ENGINE_API ENGINE_NODISCARD EngineResult host_entity_get_transform(
    const EngineHost *host,
    uint64_t entity_handle,
    HostTransformData *out_transform);

ENGINE_API ENGINE_NODISCARD EngineResult host_entity_set_transform(
    EngineHost *host,
    uint64_t entity_handle,
    const HostTransformData *transform);

ENGINE_API ENGINE_NODISCARD EngineResult host_entity_duplicate(
    EngineHost *host,
    uint64_t source_handle,
    uint64_t *out_new_handle);

ENGINE_API ENGINE_NODISCARD EngineResult host_entity_reparent(
    EngineHost *host,
    uint64_t child_handle,
    uint64_t new_parent_handle);

ENGINE_API ENGINE_NODISCARD EngineResult host_entity_get_all(
    const EngineHost *host,
    uint64_t *out_handles,
    uint32_t max_count,
    uint32_t *out_count);

#endif
