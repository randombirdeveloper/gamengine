#include "game/fps_control_bindings.h"
#include <stdio.h>
#include <string.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/core_defs.h"
#include "game/fps_control_bindings_defs.h"
#include "game/fps_input_defs.h"
#include "input/input_binding_loader.h"
#include "platform/platform_events.h"

static const char *const k_action_names[FPS_INPUT_ACTION_COUNT] = FPS_CONTROLS_ACTION_NAMES;
static const char *const k_label_keys[FPS_INPUT_ACTION_COUNT] = FPS_CONTROLS_LABEL_KEYS;

uint32_t fps_control_bindings_count(void) { return FPS_INPUT_ACTION_COUNT; }

StringView fps_control_bindings_action_name(uint32_t index)
{
    return index < FPS_INPUT_ACTION_COUNT ? string_view_from_cstr(k_action_names[index]) : string_view_empty();
}

StringView fps_control_bindings_label_key(uint32_t index)
{
    return index < FPS_INPUT_ACTION_COUNT ? string_view_from_cstr(k_label_keys[index]) : string_view_empty();
}

static EngineResult load_uri(InputActionMap *map, VfsContext *vfs, Allocator *scratch, const char *uri, bool optional)
{
    ConfigStore *store = NULL;
    EngineResult status = (map != NULL && vfs != NULL && scratch != NULL && uri != NULL)
        ? config_store_create(scratch, &store) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (status == ENGINE_RESULT_OK) {
        status = config_parser_load_vfs(store, vfs, string_view_from_cstr(uri), scratch);
    }
    if (optional && (status == ENGINE_RESULT_ERR_NOT_FOUND || status == ENGINE_RESULT_ERR_VFS_MOUNT_NOT_FOUND)) {
        status = ENGINE_RESULT_OK;
    }
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < FPS_INPUT_ACTION_COUNT; index += U32_ONE) {
        char key[FPS_CONTROLS_KEY_CAP] = {0};
        StringView spec = {0};
        snprintf(key, sizeof(key), FPS_CONTROLS_KEY_FMT, k_action_names[index]);
        EngineResult field = config_store_get_string(store, string_view_from_cstr(key), &spec);
        if (field == ENGINE_RESULT_ERR_NOT_FOUND) { continue; }
        status = field;
        InputBinding binding = {0};
        if (status == ENGINE_RESULT_OK) { status = input_binding_loader_parse_binding(spec, &binding); }
        if (status == ENGINE_RESULT_OK) {
            status = input_action_map_rebind_action(map, string_view_from_cstr(k_action_names[index]), &binding);
        }
    }
    if (store != NULL) { engine_result_ignore(config_store_destroy(store)); }
    return status;
}

EngineResult fps_control_bindings_load_user(InputActionMap *map, VfsContext *vfs, Allocator *scratch)
{
    return load_uri(map, vfs, scratch, FPS_CONTROLS_USER_URI, true);
}

EngineResult fps_control_bindings_reset_defaults(InputActionMap *map, VfsContext *vfs, Allocator *scratch)
{
    return load_uri(map, vfs, scratch, FPS_CONTROLS_DEFAULT_URI, false);
}

static const char *mouse_name(uint32_t code)
{
    if (code == (uint32_t)PLATFORM_MOUSE_BUTTON_LEFT) { return FPS_CONTROLS_MOUSE_LEFT; }
    if (code == (uint32_t)PLATFORM_MOUSE_BUTTON_MIDDLE) { return FPS_CONTROLS_MOUSE_MIDDLE; }
    if (code == (uint32_t)PLATFORM_MOUSE_BUTTON_RIGHT) { return FPS_CONTROLS_MOUSE_RIGHT; }
    if (code == (uint32_t)PLATFORM_MOUSE_BUTTON_X1) { return FPS_CONTROLS_MOUSE_X1; }
    if (code == (uint32_t)PLATFORM_MOUSE_BUTTON_X2) { return FPS_CONTROLS_MOUSE_X2; }
    return FPS_CONTROLS_UNKNOWN;
}

static EngineResult append_binding(char *buffer, size_t capacity, size_t *offset, const char *name, const InputBinding *binding)
{
    const char *prefix = binding->type == INPUT_BINDING_KEY ? INPUT_PREFIX_KEY : INPUT_PREFIX_MOUSE;
    const char *value = binding->type == INPUT_BINDING_KEY
        ? platform_scancode_name((PlatformScancode)binding->code) : mouse_name(binding->code);
    if (binding->type != INPUT_BINDING_KEY && binding->type != INPUT_BINDING_MOUSE_BUTTON) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    int written = snprintf(buffer + *offset, capacity - *offset, FPS_CONTROLS_ENTRY_FMT, name, prefix, value);
    if (written < (int)U32_ZERO || (size_t)written >= capacity - *offset) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    *offset += (size_t)written;
    return ENGINE_RESULT_OK;
}

EngineResult fps_control_bindings_save_user(const InputActionMap *map, VfsContext *vfs)
{
    if (map == NULL || vfs == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    char buffer[FPS_CONTROLS_BUFFER_CAP] = {0};
    size_t offset = strlen(FPS_CONTROLS_SECTION);
    memcpy(buffer, FPS_CONTROLS_SECTION, offset);
    EngineResult status = ENGINE_RESULT_OK;
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < FPS_INPUT_ACTION_COUNT; index += U32_ONE) {
        InputActionDesc action = {0};
        status = input_action_map_find_action(map, string_view_from_cstr(k_action_names[index]), &action);
        if (status == ENGINE_RESULT_OK && action.binding_count > SIZE_ZERO) {
            status = append_binding(buffer, sizeof(buffer), &offset, k_action_names[index], &action.bindings[INDEX_FIRST]);
        }
    }
    if (status == ENGINE_RESULT_OK) {
        status = vfs_context_write_atomic(vfs, string_view_from_cstr(FPS_CONTROLS_USER_URI),
            (ByteSpan){(const uint8_t *)buffer, offset});
    }
    return status;
}

EngineResult fps_control_bindings_rebind(InputActionMap *map, uint32_t action_index, const InputBinding *binding)
{
    if (map == NULL || binding == NULL || action_index >= FPS_INPUT_ACTION_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return input_action_map_rebind_action(map, string_view_from_cstr(k_action_names[action_index]), binding);
}

bool fps_control_bindings_capture(const InputDeviceState *state, InputBinding *out_binding)
{
    if (state == NULL || out_binding == NULL) { return false; }
    for (uint32_t code = FPS_CONTROLS_FIRST_KEY; code < (uint32_t)PLATFORM_SCANCODE_COUNT; code += U32_ONE) {
        if (!input_device_is_key_pressed(state, (PlatformScancode)code)) { continue; }
        *out_binding = (InputBinding){INPUT_BINDING_KEY, U32_ZERO, code, INPUT_AXIS_MAX};
        return true;
    }
    for (uint32_t code = FPS_CONTROLS_FIRST_MOUSE; code < (uint32_t)PLATFORM_MOUSE_BUTTON_COUNT; code += U32_ONE) {
        if (!input_device_is_mouse_pressed(state, (PlatformMouseButton)code)) { continue; }
        *out_binding = (InputBinding){INPUT_BINDING_MOUSE_BUTTON, U32_ZERO, code, INPUT_AXIS_MAX};
        return true;
    }
    return false;
}
