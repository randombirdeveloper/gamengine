#ifndef INPUT_INPUT_BINDING_LOADER_H
#define INPUT_INPUT_BINDING_LOADER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "input/input_action_map.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult input_binding_loader_parse_binding(
    StringView binding_spec,
    InputBinding *out_binding);

ENGINE_NODISCARD EngineResult input_binding_loader_load_text(
    InputActionMap *map,
    StringView config_text);

ENGINE_NODISCARD EngineResult input_binding_loader_load_vfs(
    InputActionMap *map,
    const VfsContext *vfs,
    StringView config_uri,
    Allocator *scratch_allocator);

#endif
