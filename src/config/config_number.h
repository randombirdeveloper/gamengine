#ifndef CONFIG_CONFIG_NUMBER_H
#define CONFIG_CONFIG_NUMBER_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"

ENGINE_NODISCARD EngineResult config_parse_int64_view(
    StringView lexeme,
    int64_t *out_value);

ENGINE_NODISCARD EngineResult config_parse_float64_view(
    StringView lexeme,
    double *out_value);

ENGINE_NODISCARD EngineResult config_format_int64(
    int64_t value,
    char *out_buffer,
    size_t buffer_capacity,
    size_t *out_length);

#endif
