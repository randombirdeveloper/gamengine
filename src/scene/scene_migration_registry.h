#ifndef SCENE_SCENE_MIGRATION_REGISTRY_H
#define SCENE_SCENE_MIGRATION_REGISTRY_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "scene/scene_migration_registry_defs.h"

ENGINE_NODISCARD EngineResult scene_migration_detect_version(
    const char *json_text,
    size_t length,
    uint32_t *out_version);

ENGINE_NODISCARD EngineResult scene_migration_upgrade(
    const char *input_json,
    size_t input_len,
    Allocator *allocator,
    char **out_json,
    size_t *out_len);

#endif
