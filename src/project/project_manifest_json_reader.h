#ifndef PROJECT_PROJECT_MANIFEST_JSON_READER_H
#define PROJECT_PROJECT_MANIFEST_JSON_READER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "project/project_manifest.h"

ENGINE_NODISCARD EngineResult project_manifest_json_reader_parse(
    const char *buffer,
    size_t length,
    ProjectManifest *out_manifest);

ENGINE_NODISCARD EngineResult project_manifest_json_reader_migrate(
    const char *input_buffer,
    size_t input_length,
    char *out_buffer,
    size_t capacity,
    size_t *out_written);

#endif
