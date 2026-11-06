#ifndef PROJECT_PROJECT_MANIFEST_JSON_WRITER_H
#define PROJECT_PROJECT_MANIFEST_JSON_WRITER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "project/project_manifest.h"

ENGINE_NODISCARD EngineResult project_manifest_json_writer_write(
    const ProjectManifest *manifest,
    char *out_buffer,
    size_t capacity,
    size_t *out_written);

#endif
