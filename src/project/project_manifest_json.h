#ifndef PROJECT_PROJECT_MANIFEST_JSON_H
#define PROJECT_PROJECT_MANIFEST_JSON_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "project/project_manifest.h"

ENGINE_NODISCARD EngineResult project_manifest_json_parse(
    const char *buffer,
    size_t length,
    ProjectManifest *out_manifest);

ENGINE_NODISCARD EngineResult project_manifest_json_write(
    const ProjectManifest *manifest,
    char *out_buffer,
    size_t capacity,
    size_t *out_written);

ENGINE_NODISCARD EngineResult project_manifest_json_migrate(
    const char *input_buffer,
    size_t input_length,
    char *out_buffer,
    size_t capacity,
    size_t *out_written);

#endif
