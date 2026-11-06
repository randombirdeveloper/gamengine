#ifndef HOST_HOST_REFLECT_H
#define HOST_HOST_REFLECT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "host/engine_host.h"
#include "host/host_defs.h"

void host_reflect_register_builtin(
    EngineHost *host);

ENGINE_API uint32_t host_reflect_component_count(
    const EngineHost *host);

ENGINE_API const char *host_reflect_component_name(
    const EngineHost *host,
    uint32_t index);

ENGINE_API uint32_t host_reflect_field_count(
    const EngineHost *host,
    uint32_t component_index);

ENGINE_API const char *host_reflect_field_name(
    const EngineHost *host,
    uint32_t component_index,
    uint32_t field_index);

ENGINE_API uint32_t host_reflect_field_kind(
    const EngineHost *host,
    uint32_t component_index,
    uint32_t field_index);

ENGINE_API bool host_reflect_has_component(
    const EngineHost *host,
    uint64_t entity_handle,
    const char *component_name);

ENGINE_API ENGINE_NODISCARD EngineResult host_reflect_add_component(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name);

ENGINE_API ENGINE_NODISCARD EngineResult host_reflect_remove_component(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name);

ENGINE_API ENGINE_NODISCARD EngineResult host_reflect_set_field_floats(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    const float *values,
    uint32_t float_count);

ENGINE_API ENGINE_NODISCARD EngineResult host_reflect_set_field_int(
    EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    int32_t value);

ENGINE_API ENGINE_NODISCARD EngineResult host_reflect_get_field_floats(
    const EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    float *out_values,
    uint32_t float_count);

ENGINE_API ENGINE_NODISCARD EngineResult host_reflect_get_field_int(
    const EngineHost *host,
    uint64_t entity_handle,
    const char *component_name,
    const char *field_name,
    int32_t *out_value);

#endif
