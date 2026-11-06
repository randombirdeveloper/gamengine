#ifndef HOST_HOST_SCENE_H
#define HOST_HOST_SCENE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "host/engine_host.h"
#include "host/host_defs.h"
#include "scene/scene_validation_report.h"

ENGINE_API ENGINE_NODISCARD EngineResult host_scene_new(
    EngineHost *host,
    const char *scene_name);

ENGINE_API ENGINE_NODISCARD EngineResult host_scene_load(
    EngineHost *host,
    const char *scene_vfs_path);

ENGINE_API ENGINE_NODISCARD EngineResult host_scene_save(
    EngineHost *host,
    const char *scene_vfs_path);

ENGINE_API ENGINE_NODISCARD EngineResult host_scene_validate(
    EngineHost *host,
    const char *scene_vfs_path,
    SceneValidationReport *out_report);

ENGINE_API ENGINE_NODISCARD const char *host_scene_get_name(
    const EngineHost *host);

ENGINE_API bool host_scene_is_loaded(
    const EngineHost *host);

ENGINE_API uint32_t host_scene_entity_count(
    const EngineHost *host);

#endif
