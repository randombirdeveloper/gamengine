#include "i18n/i18n_context.h"
#include <string.h>
#include "config/config_number.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

struct I18nContext {
    Allocator *allocator;
    StringInternTable shared_key_pool;
    bool has_key_pool;
    I18nLocaleDescriptor descriptors[I18N_MAX_LOCALES];
    I18nCatalog *catalogs[I18N_MAX_LOCALES];
    size_t locale_count;
    size_t active_index;
    size_t fallback_index;
    uint32_t locale_generation;
    uint64_t missing_translation_count;
};

static EngineResult build_suffixed_key(
    StringView base_key, StringView suffix, char *out_buffer, size_t capacity, StringView *out_key)
{
    size_t total_length = base_key.length_bytes + suffix.length_bytes;
    if (total_length >= capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    memcpy(out_buffer, base_key.bytes, base_key.length_bytes);
    memcpy(out_buffer + base_key.length_bytes, suffix.bytes, suffix.length_bytes);
    *out_key = string_view_from_parts(out_buffer, total_length);
    return ENGINE_RESULT_OK;
}

EngineResult i18n_context_create_from_vfs(
    Allocator *allocator, const VfsContext *vfs, StringView manifest_uri,
    StringView startup_locale_tag, I18nContext **out_context)
{
    I18nContext *context = NULL;
    I18nParsedManifest parsed_manifest = {0};
    StringInternConfig pool_config = {I18N_CATALOG_INITIAL_CAPACITY, I18N_CATALOG_ARENA_PAGE_BYTES};
    EngineResult status = ENGINE_RESULT_OK;

    if (out_context != NULL) {
        *out_context = NULL;
    }
    if (allocator == NULL || vfs == NULL || out_context == NULL || string_view_is_empty(manifest_uri)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = i18n_manifest_parse_vfs(allocator, vfs, manifest_uri, &parsed_manifest);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = allocator_alloc_zeroed(allocator, sizeof(I18nContext), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&context);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    context->allocator = allocator;
    context->locale_generation = U32_ONE;
    context->fallback_index = parsed_manifest.primary_fallback_index;
    context->locale_count = parsed_manifest.locale_count;
    memcpy(context->descriptors, parsed_manifest.locales, sizeof(parsed_manifest.locales));

    status = string_intern_create(allocator, &pool_config, &context->shared_key_pool);
    context->has_key_pool = (status == ENGINE_RESULT_OK);
    for (size_t idx = INDEX_FIRST; status == ENGINE_RESULT_OK && idx < context->locale_count; idx += INDEX_STEP) {
        StringView catalog_uri = string_view_from_parts(
            context->descriptors[idx].catalog_uri, context->descriptors[idx].catalog_uri_length);
        status = i18n_catalog_create(allocator, &context->shared_key_pool, &context->catalogs[idx]);
        if (status == ENGINE_RESULT_OK) {
            status = i18n_catalog_load_vfs(context->catalogs[idx], vfs, catalog_uri, allocator);
            if (status == ENGINE_RESULT_OK && context->descriptors[idx].supplemental_catalog_uri_length > SIZE_ZERO) {
                StringView supplemental = string_view_from_parts(context->descriptors[idx].supplemental_catalog_uri,
                    context->descriptors[idx].supplemental_catalog_uri_length);
                status = i18n_catalog_load_vfs(context->catalogs[idx], vfs, supplemental, allocator);
            }
        }
    }
    if (status == ENGINE_RESULT_OK) {
        if (string_view_is_empty(startup_locale_tag)) {
            context->active_index = context->fallback_index;
        } else {
            status = i18n_manifest_find_locale_index(
                context->descriptors, context->locale_count, startup_locale_tag, &context->active_index);
        }
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(i18n_context_destroy(context));
        return status;
    }
    *out_context = context;
    return ENGINE_RESULT_OK;
}

EngineResult i18n_context_destroy(I18nContext *context)
{
    Allocator *allocator = NULL;
    if (context == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    allocator = context->allocator;
    for (size_t idx = INDEX_FIRST; idx < I18N_MAX_LOCALES; idx += INDEX_STEP) {
        if (context->catalogs[idx] != NULL) {
            engine_result_ignore(i18n_catalog_destroy(context->catalogs[idx]));
        }
    }
    if (context->has_key_pool) {
        engine_result_ignore(string_intern_destroy(&context->shared_key_pool));
    }
    return allocator_free(allocator, context, sizeof(I18nContext));
}

EngineResult i18n_set_active_locale(I18nContext *context, StringView locale_tag)
{
    size_t target_index = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;
    if (context == NULL || string_view_is_empty(locale_tag)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    status = i18n_manifest_find_locale_index(
        context->descriptors, context->locale_count, locale_tag, &target_index);
    if (status == ENGINE_RESULT_OK) {
        context->active_index = target_index;
        context->locale_generation += U32_ONE;
    }
    return status;
}

StringView i18n_active_locale_tag(const I18nContext *context)
{
    const I18nLocaleDescriptor *desc = i18n_active_locale_descriptor(context);
    return (desc != NULL) ? string_view_from_parts(desc->tag, desc->tag_length) : string_view_empty();
}

const I18nLocaleDescriptor *i18n_active_locale_descriptor(const I18nContext *context)
{
    return (context != NULL && context->locale_count > SIZE_ZERO)
               ? &context->descriptors[context->active_index]
               : NULL;
}

uint32_t i18n_locale_generation(const I18nContext *context)
{
    return (context != NULL) ? context->locale_generation : U32_ZERO;
}

uint64_t i18n_missing_translation_count(const I18nContext *context)
{
    return (context != NULL) ? context->missing_translation_count : U64_ZERO;
}

size_t i18n_loaded_locale_count(const I18nContext *context)
{
    return (context != NULL) ? context->locale_count : SIZE_ZERO;
}

const I18nCatalog *i18n_find_catalog(const I18nContext *context, StringView locale_tag)
{
    size_t slot_index = SIZE_ZERO;
    if (context == NULL) {
        return NULL;
    }
    if (i18n_manifest_find_locale_index(context->descriptors, context->locale_count, locale_tag, &slot_index) != ENGINE_RESULT_OK) {
        return NULL;
    }
    return context->catalogs[slot_index];
}

EngineResult i18n_intern_key(I18nContext *context, StringView key_path, StringId *out_key_id)
{
    if (context == NULL || out_key_id == NULL || string_view_is_empty(key_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return string_intern_view(&context->shared_key_pool, key_path, out_key_id);
}

EngineResult i18n_get_text(I18nContext *context, StringId key_id, StringView *out_utf8_text)
{
    if (context == NULL || out_utf8_text == NULL || key_id == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (i18n_catalog_find_by_id(context->catalogs[context->active_index], key_id, out_utf8_text) == ENGINE_RESULT_OK) {
        return ENGINE_RESULT_OK;
    }
    context->missing_translation_count += U64_ONE;
    if (context->fallback_index != context->active_index &&
        i18n_catalog_find_by_id(context->catalogs[context->fallback_index], key_id, out_utf8_text) == ENGINE_RESULT_OK) {
        return ENGINE_RESULT_OK;
    }
    *out_utf8_text = string_view_from_cstr(I18N_MISSING_KEY_FALLBACK);
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult i18n_get_text_by_key(I18nContext *context, StringView key_path, StringView *out_utf8_text)
{
    if (context == NULL || out_utf8_text == NULL || string_view_is_empty(key_path)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (i18n_catalog_find_by_key(context->catalogs[context->active_index], key_path, out_utf8_text) == ENGINE_RESULT_OK) {
        return ENGINE_RESULT_OK;
    }
    context->missing_translation_count += U64_ONE;
    if (context->fallback_index != context->active_index &&
        i18n_catalog_find_by_key(context->catalogs[context->fallback_index], key_path, out_utf8_text) == ENGINE_RESULT_OK) {
        return ENGINE_RESULT_OK;
    }
    *out_utf8_text = string_view_from_cstr(I18N_MISSING_KEY_FALLBACK);
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult i18n_format_text(
    I18nContext *context, Allocator *out_allocator, StringId key_id,
    const I18nFormatParam *params, size_t param_count, char **out_utf8, size_t *out_length_bytes)
{
    StringView template_text = {0};
    EngineResult status = i18n_get_text(context, key_id, &template_text);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    return i18n_formatter_format(out_allocator, template_text, params, param_count, out_utf8, out_length_bytes);
}

EngineResult i18n_format_plural(
    I18nContext *context, Allocator *out_allocator, StringView base_key_path, int64_t count,
    const I18nFormatParam *extra_params, size_t extra_param_count, char **out_utf8, size_t *out_length_bytes)
{
    char key_buffer[I18N_FMT_MAX_KEY_PATH_BYTES] = {0};
    char count_buffer[I18N_FMT_INT64_BUF_BYTES] = {0};
    size_t count_length = SIZE_ZERO;
    I18nFormatParam merged_params[I18N_FMT_MAX_TOKENS] = {0};
    StringView suffixed_key = {0};
    StringView template_text = {0};
    bool resolved_zero = false;
    EngineResult status = ENGINE_RESULT_OK;

    if (context == NULL || out_allocator == NULL || string_view_is_empty(base_key_path) ||
        (extra_param_count > SIZE_ZERO && extra_params == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if ((extra_param_count + SIZE_ONE) > I18N_FMT_MAX_TOKENS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (count == I18N_PLURAL_COUNT_ZERO) {
        status = build_suffixed_key(
            base_key_path, string_view_from_cstr(I18N_PLURAL_SUFFIX_ZERO), key_buffer, sizeof(key_buffer), &suffixed_key);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        resolved_zero = (i18n_catalog_find_by_key(context->catalogs[context->active_index], suffixed_key, &template_text) == ENGINE_RESULT_OK);
    }
    if (!resolved_zero) {
        I18nPluralCategory category = i18n_plural_select(context->descriptors[context->active_index].plural_rule, count);
        status = build_suffixed_key(
            base_key_path, i18n_plural_category_suffix(category), key_buffer, sizeof(key_buffer), &suffixed_key);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
        status = i18n_get_text_by_key(context, suffixed_key, &template_text);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }
    status = config_format_int64(count, count_buffer, sizeof(count_buffer), &count_length);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    for (size_t idx = INDEX_FIRST; idx < extra_param_count; idx += INDEX_STEP) {
        merged_params[idx] = extra_params[idx];
    }
    merged_params[extra_param_count].name = string_view_from_cstr(I18N_FMT_PARAM_COUNT);
    merged_params[extra_param_count].value = string_view_from_parts(count_buffer, count_length);
    return i18n_formatter_format(
        out_allocator, template_text, merged_params, extra_param_count + SIZE_ONE, out_utf8, out_length_bytes);
}
