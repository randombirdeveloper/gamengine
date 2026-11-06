#include "project/project_manifest_json.h"
#include "project/project_manifest_json_reader.h"
#include "project/project_manifest_json_writer.h"

EngineResult project_manifest_json_parse(
    const char *buffer,
    size_t length,
    ProjectManifest *out_manifest)
{
    return project_manifest_json_reader_parse(buffer, length, out_manifest);
}

EngineResult project_manifest_json_write(
    const ProjectManifest *manifest,
    char *out_buffer,
    size_t capacity,
    size_t *out_written)
{
    return project_manifest_json_writer_write(manifest, out_buffer, capacity, out_written);
}

EngineResult project_manifest_json_migrate(
    const char *input_buffer,
    size_t input_length,
    char *out_buffer,
    size_t capacity,
    size_t *out_written)
{
    return project_manifest_json_reader_migrate(input_buffer, input_length, out_buffer, capacity, out_written);
}
