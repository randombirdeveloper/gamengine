#ifndef I18N_I18N_CONTEXT_H
#define I18N_I18N_CONTEXT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "containers/string_intern.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "i18n/i18n_catalog.h"
#include "i18n/i18n_defs.h"
#include "i18n/i18n_formatter.h"
#include "i18n/i18n_manifest.h"
#include "i18n/i18n_plural.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct I18nContext I18nContext;

ENGINE_NODISCARD EngineResult i18n_context_create_from_vfs(
    Allocator *allocator,
    const VfsContext *vfs,
    StringView manifest_uri,
    StringView startup_locale_tag,
    I18nContext **out_context);

ENGINE_NODISCARD EngineResult i18n_context_destroy(I18nContext *context);

ENGINE_NODISCARD EngineResult i18n_set_active_locale(
    I18nContext *context,
    StringView locale_tag);

StringView i18n_active_locale_tag(const I18nContext *context);

const I18nLocaleDescriptor *i18n_active_locale_descriptor(const I18nContext *context);

uint32_t i18n_locale_generation(const I18nContext *context);

uint64_t i18n_missing_translation_count(const I18nContext *context);

size_t i18n_loaded_locale_count(const I18nContext *context);

const I18nCatalog *i18n_find_catalog(
    const I18nContext *context,
    StringView locale_tag);

ENGINE_NODISCARD EngineResult i18n_intern_key(
    I18nContext *context,
    StringView key_path,
    StringId *out_key_id);

ENGINE_NODISCARD EngineResult i18n_get_text(
    I18nContext *context,
    StringId key_id,
    StringView *out_utf8_text);

ENGINE_NODISCARD EngineResult i18n_get_text_by_key(
    I18nContext *context,
    StringView key_path,
    StringView *out_utf8_text);

ENGINE_NODISCARD EngineResult i18n_format_text(
    I18nContext *context,
    Allocator *out_allocator,
    StringId key_id,
    const I18nFormatParam *params,
    size_t param_count,
    char **out_utf8,
    size_t *out_length_bytes);

ENGINE_NODISCARD EngineResult i18n_format_plural(
    I18nContext *context,
    Allocator *out_allocator,
    StringView base_key_path,
    int64_t count,
    const I18nFormatParam *extra_params,
    size_t extra_param_count,
    char **out_utf8,
    size_t *out_length_bytes);

#endif
