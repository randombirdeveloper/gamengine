#include "i18n/i18n_manifest.h"
#include <string.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/core_defs.h"

static EngineResult copy_view_bounded(
    StringView source, char *dest_buffer, size_t buffer_capacity, size_t *out_length)
{
    if (source.length_bytes == SIZE_ZERO || source.length_bytes >= buffer_capacity) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    memcpy(dest_buffer, source.bytes, source.length_bytes);
    dest_buffer[source.length_bytes] = CHAR_NULL_TERMINATOR;
    *out_length = source.length_bytes;
    return ENGINE_RESULT_OK;
}

static EngineResult build_locale_field_key(
    StringView locale_tag, const char *field_suffix, char *out_buffer, size_t capacity, StringView *out_key)
{
    StringView prefix = string_view_from_cstr(I18N_MANIFEST_SECTION_PREFIX);
    StringView suffix = string_view_from_cstr(field_suffix);
    size_t total_length = prefix.length_bytes + locale_tag.length_bytes + suffix.length_bytes;
    if (total_length >= capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    memcpy(out_buffer, prefix.bytes, prefix.length_bytes);
    for (size_t idx = INDEX_FIRST; idx < locale_tag.length_bytes; idx += INDEX_STEP) {
        char ch = locale_tag.bytes[idx];
        out_buffer[prefix.length_bytes + idx] = (ch == I18N_CHAR_HYPHEN) ? I18N_CHAR_UNDERSCORE : ch;
    }
    memcpy(out_buffer + prefix.length_bytes + locale_tag.length_bytes, suffix.bytes, suffix.length_bytes);
    *out_key = string_view_from_parts(out_buffer, total_length);
    return ENGINE_RESULT_OK;
}

static EngineResult read_required_string_field(
    const ConfigStore *store, StringView tag, const char *field_suffix, StringView *out_value)
{
    char key_buffer[I18N_FMT_MAX_KEY_PATH_BYTES] = {0};
    StringView key_view = {0};
    EngineResult status = build_locale_field_key(tag, field_suffix, key_buffer, sizeof(key_buffer), &key_view);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (config_store_get_string(store, key_view, out_value) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult load_unicode_ranges(
    const ConfigStore *store, StringView tag, I18nLocaleDescriptor *out_descriptor)
{
    char key_buffer[I18N_FMT_MAX_KEY_PATH_BYTES] = {0};
    StringView key_view = {0};
    const ConfigValue *range_elements = NULL;
    size_t range_count = SIZE_ZERO;
    EngineResult status = build_locale_field_key(
        tag, I18N_MANIFEST_FIELD_UNICODE_RANGES, key_buffer, sizeof(key_buffer), &key_view);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (config_store_get_array(store, key_view, &range_elements, &range_count) != ENGINE_RESULT_OK ||
        range_count == SIZE_ZERO || range_count > I18N_MAX_UNICODE_RANGE_VALUES ||
        (range_count % I18N_UNICODE_RANGE_PAIR_STRIDE) != SIZE_ZERO) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    for (size_t idx = INDEX_FIRST; idx < range_count; idx += INDEX_STEP) {
        if (range_elements[idx].type != CONFIG_VALUE_TYPE_INT64 ||
            range_elements[idx].int64_val < I18N_PLURAL_COUNT_ZERO ||
            (uint64_t)range_elements[idx].int64_val > (uint64_t)I18N_UNICODE_MAX_VALID) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        out_descriptor->unicode_ranges[idx] = (uint32_t)range_elements[idx].int64_val;
    }
    out_descriptor->unicode_range_value_count = range_count;
    return ENGINE_RESULT_OK;
}

static EngineResult parse_single_descriptor(
    const ConfigStore *store, StringView tag, I18nLocaleDescriptor *out_descriptor)
{
    StringView field_value = {0};
    char key_buffer[I18N_FMT_MAX_KEY_PATH_BYTES] = {0};
    StringView key_view = {0};
    EngineResult status = read_required_string_field(store, tag, I18N_MANIFEST_FIELD_TAG, &field_value);
    if (status != ENGINE_RESULT_OK || !string_view_equals(field_value, tag)) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    status = copy_view_bounded(field_value, out_descriptor->tag, sizeof(out_descriptor->tag), &out_descriptor->tag_length);
    if (status == ENGINE_RESULT_OK) {
        status = read_required_string_field(store, tag, I18N_MANIFEST_FIELD_DISPLAY_NAME, &field_value);
    }
    if (status == ENGINE_RESULT_OK) {
        status = copy_view_bounded(
            field_value, out_descriptor->display_name_native,
            sizeof(out_descriptor->display_name_native), &out_descriptor->display_name_length);
    }
    if (status == ENGINE_RESULT_OK) {
        status = read_required_string_field(store, tag, I18N_MANIFEST_FIELD_CATALOG_URI, &field_value);
    }
    if (status == ENGINE_RESULT_OK) {
        status = copy_view_bounded(
            field_value, out_descriptor->catalog_uri,
            sizeof(out_descriptor->catalog_uri), &out_descriptor->catalog_uri_length);
    }
    if (status == ENGINE_RESULT_OK) {
        status = build_locale_field_key(tag, I18N_MANIFEST_FIELD_SUPPLEMENTAL_URI, key_buffer, sizeof(key_buffer), &key_view);
        if (status == ENGINE_RESULT_OK) {
            EngineResult optional = config_store_get_string(store, key_view, &field_value);
            if (optional == ENGINE_RESULT_OK) {
                status = copy_view_bounded(field_value, out_descriptor->supplemental_catalog_uri,
                    sizeof(out_descriptor->supplemental_catalog_uri), &out_descriptor->supplemental_catalog_uri_length);
            } else if (optional != ENGINE_RESULT_ERR_NOT_FOUND) { status = optional; }
        }
    }
    if (status == ENGINE_RESULT_OK) {
        status = read_required_string_field(store, tag, I18N_MANIFEST_FIELD_FONT_ASSET, &field_value);
    }
    if (status == ENGINE_RESULT_OK) {
        status = copy_view_bounded(
            field_value, out_descriptor->primary_font_asset,
            sizeof(out_descriptor->primary_font_asset), &out_descriptor->primary_font_length);
    }
    if (status == ENGINE_RESULT_OK) {
        status = read_required_string_field(store, tag, I18N_MANIFEST_FIELD_PLURAL_RULE, &field_value);
    }
    if (status == ENGINE_RESULT_OK) {
        status = i18n_plural_parse_rule(field_value, &out_descriptor->plural_rule);
    }
    if (status == ENGINE_RESULT_OK) {
        status = read_required_string_field(store, tag, I18N_MANIFEST_FIELD_TEXT_DIR, &field_value);
    }
    if (status == ENGINE_RESULT_OK) {
        if (!string_view_equals_cstr(field_value, I18N_TEXT_DIR_LTR) &&
            !string_view_equals_cstr(field_value, I18N_TEXT_DIR_RTL)) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        out_descriptor->text_direction = string_view_equals_cstr(field_value, I18N_TEXT_DIR_RTL)
                                             ? I18N_TEXT_DIRECTION_RTL
                                             : I18N_TEXT_DIRECTION_LTR;
    }
    if (status == ENGINE_RESULT_OK &&
        build_locale_field_key(tag, I18N_MANIFEST_FIELD_DOTTED_I, key_buffer, sizeof(key_buffer), &key_view) == ENGINE_RESULT_OK) {
        EngineResult opt_status = config_store_get_bool(store, key_view, &out_descriptor->uppercase_dotted_i_mode);
        if (opt_status != ENGINE_RESULT_OK && opt_status != ENGINE_RESULT_ERR_NOT_FOUND) {
            return opt_status;
        }
    }
    return (status == ENGINE_RESULT_OK) ? load_unicode_ranges(store, tag, out_descriptor) : status;
}

EngineResult i18n_manifest_find_locale_index(
    const I18nLocaleDescriptor *locales, size_t locale_count, StringView locale_tag, size_t *out_index)
{
    if (locales == NULL || out_index == NULL || string_view_is_empty(locale_tag)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t idx = INDEX_FIRST; idx < locale_count; idx += INDEX_STEP) {
        StringView candidate = string_view_from_parts(locales[idx].tag, locales[idx].tag_length);
        if (string_view_equals(candidate, locale_tag)) {
            *out_index = idx;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_I18N_LOCALE_NOT_LOADED;
}

EngineResult i18n_manifest_parse_vfs(
    Allocator *scratch_allocator, const VfsContext *vfs,
    StringView manifest_uri, I18nParsedManifest *out_manifest)
{
    ConfigStore *store = NULL;
    const ConfigValue *tag_elements = NULL;
    size_t tag_count = SIZE_ZERO;
    StringView fallback_tag = {0};
    EngineResult status = ENGINE_RESULT_OK;

    if (scratch_allocator == NULL || vfs == NULL || out_manifest == NULL || string_view_is_empty(manifest_uri)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_manifest = (I18nParsedManifest)CORE_ZERO_INIT;
    status = config_store_create(scratch_allocator, &store);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = config_parser_load_vfs(store, vfs, manifest_uri, scratch_allocator);
    if (status == ENGINE_RESULT_OK) {
        if (config_store_get_array(store, string_view_from_cstr(I18N_MANIFEST_KEY_SUPPORTED_TAGS), &tag_elements, &tag_count) != ENGINE_RESULT_OK ||
            config_store_get_string(store, string_view_from_cstr(I18N_MANIFEST_KEY_PRIMARY_FALLBACK), &fallback_tag) != ENGINE_RESULT_OK ||
            tag_count == SIZE_ZERO || tag_count > I18N_MAX_LOCALES) {
            status = ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    for (size_t idx = INDEX_FIRST; status == ENGINE_RESULT_OK && idx < tag_count; idx += INDEX_STEP) {
        if (tag_elements[idx].type != CONFIG_VALUE_TYPE_STRING) {
            status = ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
            break;
        }
        status = parse_single_descriptor(store, tag_elements[idx].string_val, &out_manifest->locales[idx]);
        if (status == ENGINE_RESULT_OK) {
            out_manifest->locale_count = idx + SIZE_ONE;
        }
    }
    if (status == ENGINE_RESULT_OK &&
        i18n_manifest_find_locale_index(
            out_manifest->locales, out_manifest->locale_count, fallback_tag, &out_manifest->primary_fallback_index) != ENGINE_RESULT_OK) {
        status = ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    engine_result_ignore(config_store_destroy(store));
    return status;
}
