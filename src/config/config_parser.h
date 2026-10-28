#ifndef CONFIG_CONFIG_PARSER_H
#define CONFIG_CONFIG_PARSER_H

#include <stddef.h>
#include "config/config_store.h"
#include "config/config_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult config_parser_parse_value_text(
    ConfigStore *store,
    StringView value_text,
    ConfigValue *out_value);

ENGINE_NODISCARD EngineResult config_parser_parse_text(
    ConfigStore *store,
    StringView utf8_text);

ENGINE_NODISCARD EngineResult config_parser_load_vfs(
    ConfigStore *store,
    const VfsContext *vfs,
    StringView uri,
    Allocator *scratch_allocator);

ENGINE_NODISCARD EngineResult config_parser_apply_cli_overrides(
    ConfigStore *store,
    size_t arg_count,
    const StringView *args);

#endif
