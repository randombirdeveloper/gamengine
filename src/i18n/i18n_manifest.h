#ifndef I18N_I18N_MANIFEST_H
#define I18N_I18N_MANIFEST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "i18n/i18n_defs.h"
#include "i18n/i18n_plural.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef enum I18nTextDirection {
    I18N_TEXT_DIRECTION_LTR = 0,
    I18N_TEXT_DIRECTION_RTL = 1
} I18nTextDirection;

typedef struct I18nLocaleDescriptor {
    char tag[I18N_MAX_TAG_BYTES];
    size_t tag_length;
    char display_name_native[I18N_MAX_DISPLAY_NAME_BYTES];
    size_t display_name_length;
    char catalog_uri[I18N_FMT_MAX_KEY_PATH_BYTES];
    size_t catalog_uri_length;
    char supplemental_catalog_uri[I18N_FMT_MAX_KEY_PATH_BYTES];
    size_t supplemental_catalog_uri_length;
    char primary_font_asset[I18N_MAX_FONT_KEY_BYTES];
    size_t primary_font_length;
    I18nPluralRule plural_rule;
    I18nTextDirection text_direction;
    bool uppercase_dotted_i_mode;
    uint32_t unicode_ranges[I18N_MAX_UNICODE_RANGE_VALUES];
    size_t unicode_range_value_count;
} I18nLocaleDescriptor;

typedef struct I18nParsedManifest {
    I18nLocaleDescriptor locales[I18N_MAX_LOCALES];
    size_t locale_count;
    size_t primary_fallback_index;
} I18nParsedManifest;

ENGINE_NODISCARD EngineResult i18n_manifest_parse_vfs(
    Allocator *scratch_allocator,
    const VfsContext *vfs,
    StringView manifest_uri,
    I18nParsedManifest *out_manifest);

ENGINE_NODISCARD EngineResult i18n_manifest_find_locale_index(
    const I18nLocaleDescriptor *locales,
    size_t locale_count,
    StringView locale_tag,
    size_t *out_index);

#endif
