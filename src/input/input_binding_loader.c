#include "input/input_binding_loader.h"
#include <string.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"
#include "platform/platform_defs.h"
#include "platform/platform_events.h"

static PlatformMouseButton parse_mouse_button(StringView name)
{
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_MOUSE_LEFT))) { return PLATFORM_MOUSE_BUTTON_LEFT; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_MOUSE_MIDDLE))) { return PLATFORM_MOUSE_BUTTON_MIDDLE; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_MOUSE_RIGHT))) { return PLATFORM_MOUSE_BUTTON_RIGHT; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_MOUSE_X1))) { return PLATFORM_MOUSE_BUTTON_X1; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_MOUSE_X2))) { return PLATFORM_MOUSE_BUTTON_X2; }
    return PLATFORM_MOUSE_BUTTON_NONE;
}

static PlatformGamepadButton parse_gamepad_button(StringView name)
{
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_GP_SOUTH))) { return PLATFORM_GAMEPAD_BUTTON_SOUTH; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_GP_EAST))) { return PLATFORM_GAMEPAD_BUTTON_EAST; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_GP_WEST))) { return PLATFORM_GAMEPAD_BUTTON_WEST; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_GP_NORTH))) { return PLATFORM_GAMEPAD_BUTTON_NORTH; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_GP_START))) { return PLATFORM_GAMEPAD_BUTTON_START; }
    if (string_view_equals(name, string_view_from_cstr(INPUT_STR_GP_BACK))) { return PLATFORM_GAMEPAD_BUTTON_BACK; }
    return PLATFORM_GAMEPAD_BUTTON_COUNT;
}

EngineResult input_binding_loader_parse_binding(StringView spec, InputBinding *out_binding)
{
    StringView pfx_key = string_view_from_cstr(INPUT_PREFIX_KEY);
    StringView pfx_mouse = string_view_from_cstr(INPUT_PREFIX_MOUSE);
    StringView pfx_gp = string_view_from_cstr(INPUT_PREFIX_GAMEPAD);
    StringView sub = {0};

    if (out_binding == NULL || string_view_is_empty(spec)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_binding = (InputBinding)CORE_ZERO_INIT;
    out_binding->scale = INPUT_AXIS_MAX;

    if (string_view_starts_with(spec, pfx_key)) {
        engine_result_ignore(string_view_slice(spec, pfx_key.length_bytes, spec.length_bytes - pfx_key.length_bytes, &sub));
        PlatformScancode sc = platform_scancode_from_name(sub);
        if (sc == PLATFORM_SCANCODE_UNKNOWN) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        out_binding->type = INPUT_BINDING_KEY;
        out_binding->code = (uint32_t)sc;
        return ENGINE_RESULT_OK;
    }
    if (string_view_starts_with(spec, pfx_mouse)) {
        engine_result_ignore(string_view_slice(spec, pfx_mouse.length_bytes, spec.length_bytes - pfx_mouse.length_bytes, &sub));
        PlatformMouseButton mb = parse_mouse_button(sub);
        if (mb == PLATFORM_MOUSE_BUTTON_NONE) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        out_binding->type = INPUT_BINDING_MOUSE_BUTTON;
        out_binding->code = (uint32_t)mb;
        return ENGINE_RESULT_OK;
    }
    if (string_view_starts_with(spec, pfx_gp)) {
        engine_result_ignore(string_view_slice(spec, pfx_gp.length_bytes, spec.length_bytes - pfx_gp.length_bytes, &sub));
        PlatformGamepadButton gb = parse_gamepad_button(sub);
        if (gb == PLATFORM_GAMEPAD_BUTTON_COUNT) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        out_binding->type = INPUT_BINDING_GAMEPAD_BUTTON;
        out_binding->code = (uint32_t)gb;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
}

static EngineResult parse_axis_2d_spec(StringView csv, Axis2DDesc *out_desc)
{
    size_t pos1 = SIZE_ZERO;
    size_t pos2 = SIZE_ZERO;
    size_t pos3 = SIZE_ZERO;
    StringView p_x = {0};
    StringView n_x = {0};
    StringView p_y = {0};
    StringView n_y = {0};
    EngineResult st = string_view_find_byte(csv, INPUT_CHAR_COMMA, &pos1);
    if (st == ENGINE_RESULT_OK) {
        StringView rem1 = {0};
        engine_result_ignore(string_view_slice(csv, SIZE_ZERO, pos1, &p_x));
        engine_result_ignore(string_view_slice(csv, pos1 + SIZE_ONE, csv.length_bytes - (pos1 + SIZE_ONE), &rem1));
        st = string_view_find_byte(rem1, INPUT_CHAR_COMMA, &pos2);
        if (st == ENGINE_RESULT_OK) {
            StringView rem2 = {0};
            engine_result_ignore(string_view_slice(rem1, SIZE_ZERO, pos2, &n_x));
            engine_result_ignore(string_view_slice(rem1, pos2 + SIZE_ONE, rem1.length_bytes - (pos2 + SIZE_ONE), &rem2));
            st = string_view_find_byte(rem2, INPUT_CHAR_COMMA, &pos3);
            if (st == ENGINE_RESULT_OK) {
                engine_result_ignore(string_view_slice(rem2, SIZE_ZERO, pos3, &p_y));
                engine_result_ignore(string_view_slice(rem2, pos3 + SIZE_ONE, rem2.length_bytes - (pos3 + SIZE_ONE), &n_y));
            }
        }
    }
    if (st != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(p_x), &out_desc->pos_x);
    if (st == ENGINE_RESULT_OK) {
        st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(n_x), &out_desc->neg_x);
    }
    if (st == ENGINE_RESULT_OK) {
        st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(p_y), &out_desc->pos_y);
    }
    if (st == ENGINE_RESULT_OK) {
        st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(n_y), &out_desc->neg_y);
    }
    return st;
}

static EngineResult parse_axis_3d_spec(StringView csv, Axis3DDesc *out_desc)
{
    size_t commas[INPUT_AXIS_3D_COMMAS] = {0};
    size_t found_count = SIZE_ZERO;
    size_t search_start = SIZE_ZERO;
    StringView parts[INPUT_AXIS_3D_PARTS] = {0};

    for (size_t idx = INDEX_FIRST; idx < csv.length_bytes && found_count < INPUT_AXIS_3D_COMMAS; idx += INDEX_STEP) {
        if (csv.bytes[idx] == INPUT_CHAR_COMMA) {
            commas[found_count++] = idx;
        }
    }
    if (found_count < INPUT_AXIS_3D_COMMAS) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    search_start = SIZE_ZERO;
    for (size_t i = INDEX_FIRST; i < INPUT_AXIS_3D_COMMAS; i += INDEX_STEP) {
        engine_result_ignore(string_view_slice(csv, search_start, commas[i] - search_start, &parts[i]));
        search_start = commas[i] + SIZE_ONE;
    }
    engine_result_ignore(string_view_slice(csv, search_start, csv.length_bytes - search_start, &parts[INPUT_PART_INDEX_5]));

    EngineResult st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(parts[INPUT_PART_INDEX_0]), &out_desc->pos_x);
    if (st == ENGINE_RESULT_OK) {
        st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(parts[INPUT_PART_INDEX_1]), &out_desc->neg_x);
    }
    if (st == ENGINE_RESULT_OK) {
        st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(parts[INPUT_PART_INDEX_2]), &out_desc->pos_y);
    }
    if (st == ENGINE_RESULT_OK) {
        st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(parts[INPUT_PART_INDEX_3]), &out_desc->neg_y);
    }
    if (st == ENGINE_RESULT_OK) {
        st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(parts[INPUT_PART_INDEX_4]), &out_desc->pos_z);
    }
    if (st == ENGINE_RESULT_OK) {
        st = input_binding_loader_parse_binding(string_view_trim_ascii_whitespace(parts[INPUT_PART_INDEX_5]), &out_desc->neg_z);
    }
    return st;
}

EngineResult input_binding_loader_load_text(InputActionMap *map, StringView config_text)
{
    ConfigStore *store = NULL;
    Allocator *allocator = (map != NULL) ? input_action_map_get_allocator(map) : NULL;
    StringView sec_act = string_view_from_cstr(INPUT_SECTION_ACTIONS);
    StringView sec_ax2 = string_view_from_cstr(INPUT_SECTION_AXES_2D);
    StringView sec_ax3 = string_view_from_cstr(INPUT_SECTION_AXES_3D);
    EngineResult st = (allocator != NULL) ? config_store_create(allocator, &store) : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = config_parser_parse_text(store, config_text);
    for (size_t i = INDEX_FIRST; st == ENGINE_RESULT_OK && i < config_store_entry_count(store); i += INDEX_STEP) {
        StringView key = {0};
        const ConfigValue *val = NULL;
        st = config_store_entry_at(store, i, &key, &val);
        if (st == ENGINE_RESULT_OK && val->type == CONFIG_VALUE_TYPE_STRING) {
            StringView sub_name = {0};
            if (string_view_starts_with(key, sec_act)) {
                InputBinding b = {0};
                engine_result_ignore(string_view_slice(key, sec_act.length_bytes, key.length_bytes - sec_act.length_bytes, &sub_name));
                st = input_binding_loader_parse_binding(val->string_val, &b);
                if (st == ENGINE_RESULT_OK) {
                    st = input_action_map_bind_action(map, sub_name, &b, NULL);
                }
            } else if (string_view_starts_with(key, sec_ax2)) {
                Axis2DDesc d2 = {0};
                engine_result_ignore(string_view_slice(key, sec_ax2.length_bytes, key.length_bytes - sec_ax2.length_bytes, &sub_name));
                st = parse_axis_2d_spec(val->string_val, &d2);
                if (st == ENGINE_RESULT_OK) {
                    st = input_action_map_bind_axis_2d(map, sub_name, &d2, NULL);
                }
            } else if (string_view_starts_with(key, sec_ax3)) {
                Axis3DDesc d3 = {0};
                engine_result_ignore(string_view_slice(key, sec_ax3.length_bytes, key.length_bytes - sec_ax3.length_bytes, &sub_name));
                st = parse_axis_3d_spec(val->string_val, &d3);
                if (st == ENGINE_RESULT_OK) {
                    st = input_action_map_bind_axis_3d(map, sub_name, &d3, NULL);
                }
            }
        }
    }
    engine_result_ignore(config_store_destroy(store));
    return st;
}

EngineResult input_binding_loader_load_vfs(
    InputActionMap *map, const VfsContext *vfs, StringView config_uri, Allocator *scratch_allocator)
{
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    EngineResult st = (map != NULL && vfs != NULL && scratch_allocator != NULL)
                          ? vfs_context_read_entire_file(vfs, config_uri, scratch_allocator, &bytes, &size)
                          : ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (st != ENGINE_RESULT_OK) {
        return st;
    }
    st = input_binding_loader_load_text(map, string_view_from_parts((const char *)bytes, size));
    engine_result_ignore(allocator_free(scratch_allocator, bytes, size));
    return st;
}
