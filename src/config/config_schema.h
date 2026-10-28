#ifndef CONFIG_CONFIG_SCHEMA_H
#define CONFIG_CONFIG_SCHEMA_H

#include <stdbool.h>
#include <stddef.h>
#include "config/config_store.h"
#include "config/config_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"

typedef struct ConfigFieldSchema {
    const char *key_path;
    ConfigValueType expected_type;
    bool is_required;
    double min_numeric_bound;
    double max_numeric_bound;
} ConfigFieldSchema;

ENGINE_NODISCARD EngineResult config_schema_validate_section(
    const ConfigStore *store,
    const ConfigFieldSchema *fields,
    size_t field_count);

ENGINE_NODISCARD EngineResult config_schema_validate_ex(
    const ConfigStore *store,
    const ConfigFieldSchema *fields,
    size_t field_count,
    StringView *out_failed_key);

#endif
