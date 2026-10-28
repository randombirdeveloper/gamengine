#ifndef CONFIG_CONFIG_STORE_H
#define CONFIG_CONFIG_STORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "config/config_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"

typedef struct ConfigStore ConfigStore;

ENGINE_NODISCARD EngineResult config_store_create(
    Allocator *allocator,
    ConfigStore **out_store);

ENGINE_NODISCARD EngineResult config_store_destroy(ConfigStore *store);

Allocator *config_store_allocator(const ConfigStore *store);

ENGINE_NODISCARD EngineResult config_store_intern_string(
    ConfigStore *store,
    StringView text,
    StringView *out_interned);

ENGINE_NODISCARD EngineResult config_store_make_array(
    ConfigStore *store,
    ConfigValueType element_type,
    const ConfigValue *elements,
    size_t element_count,
    ConfigValue *out_array_value);

void config_store_release_value(
    ConfigStore *store,
    ConfigValue *value);

ENGINE_NODISCARD EngineResult config_store_set(
    ConfigStore *store,
    StringView key_path,
    ConfigValue value);

ENGINE_NODISCARD EngineResult config_store_find(
    const ConfigStore *store,
    StringView key_path,
    const ConfigValue **out_value);

ENGINE_NODISCARD EngineResult config_store_get_bool(
    const ConfigStore *store,
    StringView key_path,
    bool *out_value);

ENGINE_NODISCARD EngineResult config_store_get_int64(
    const ConfigStore *store,
    StringView key_path,
    int64_t *out_value);

ENGINE_NODISCARD EngineResult config_store_get_float64(
    const ConfigStore *store,
    StringView key_path,
    double *out_value);

ENGINE_NODISCARD EngineResult config_store_get_string(
    const ConfigStore *store,
    StringView key_path,
    StringView *out_value);

ENGINE_NODISCARD EngineResult config_store_get_tuple(
    const ConfigStore *store,
    StringView key_path,
    size_t expected_arity,
    double *out_elements);

ENGINE_NODISCARD EngineResult config_store_get_array(
    const ConfigStore *store,
    StringView key_path,
    const ConfigValue **out_elements,
    size_t *out_count);

size_t config_store_entry_count(const ConfigStore *store);

ENGINE_NODISCARD EngineResult config_store_entry_at(
    const ConfigStore *store,
    size_t index,
    StringView *out_key_path,
    const ConfigValue **out_value);

#endif
