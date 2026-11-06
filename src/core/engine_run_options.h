#ifndef CORE_ENGINE_RUN_OPTIONS_H
#define CORE_ENGINE_RUN_OPTIONS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"

typedef struct EngineRunOptions {
    uint32_t frame_limit;
    uint32_t width;
    uint32_t height;
    uint32_t duration_seconds;
    StringView telemetry_uri;
    StringView snapshot_uri;
    uint32_t snapshot_variant;
    StringView locale_tag;
    StringView route_name;
    StringView project_root;
    bool benchmark;
} EngineRunOptions;

ENGINE_NODISCARD EngineResult engine_run_options_parse(int argc, char **argv, EngineRunOptions *out_options);

#endif
