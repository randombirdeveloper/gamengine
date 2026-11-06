#ifndef GAME_FPS_CONTROL_BINDINGS_H
#define GAME_FPS_CONTROL_BINDINGS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "input/input_action_map.h"
#include "input/input_device_state.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

uint32_t fps_control_bindings_count(void);
StringView fps_control_bindings_action_name(uint32_t index);
StringView fps_control_bindings_label_key(uint32_t index);

ENGINE_NODISCARD EngineResult fps_control_bindings_load_user(
    InputActionMap *map, VfsContext *vfs, Allocator *scratch);

ENGINE_NODISCARD EngineResult fps_control_bindings_reset_defaults(
    InputActionMap *map, VfsContext *vfs, Allocator *scratch);

ENGINE_NODISCARD EngineResult fps_control_bindings_save_user(
    const InputActionMap *map, VfsContext *vfs);

ENGINE_NODISCARD EngineResult fps_control_bindings_rebind(
    InputActionMap *map, uint32_t action_index, const InputBinding *binding);

bool fps_control_bindings_capture(
    const InputDeviceState *state, InputBinding *out_binding);

#endif
