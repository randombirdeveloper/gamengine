#ifndef I18N_I18N_CATALOG_H
#define I18N_I18N_CATALOG_H

#include <stddef.h>
#include "containers/string_intern.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct I18nCatalog I18nCatalog;

ENGINE_NODISCARD EngineResult i18n_catalog_create(
    Allocator *allocator,
    StringInternTable *shared_key_pool,
    I18nCatalog **out_catalog);

ENGINE_NODISCARD EngineResult i18n_catalog_destroy(I18nCatalog *catalog);

ENGINE_NODISCARD EngineResult i18n_catalog_intern_key(
    I18nCatalog *catalog,
    StringView key_path,
    StringId *out_key_id);

ENGINE_NODISCARD EngineResult i18n_catalog_set(
    I18nCatalog *catalog,
    StringView key_path,
    StringView utf8_value,
    StringId *out_key_id);

ENGINE_NODISCARD EngineResult i18n_catalog_parse_text(
    I18nCatalog *catalog,
    StringView utf8_loc_text);

ENGINE_NODISCARD EngineResult i18n_catalog_load_vfs(
    I18nCatalog *catalog,
    const VfsContext *vfs,
    StringView uri,
    Allocator *scratch_allocator);

ENGINE_NODISCARD EngineResult i18n_catalog_find_by_id(
    const I18nCatalog *catalog,
    StringId key_id,
    StringView *out_utf8_value);

ENGINE_NODISCARD EngineResult i18n_catalog_find_by_key(
    const I18nCatalog *catalog,
    StringView key_path,
    StringView *out_utf8_value);

size_t i18n_catalog_entry_count(const I18nCatalog *catalog);

ENGINE_NODISCARD EngineResult i18n_catalog_entry_at(
    const I18nCatalog *catalog,
    size_t index,
    StringView *out_key_path,
    StringView *out_utf8_value);

ENGINE_NODISCARD EngineResult i18n_catalog_verify_parity(
    const I18nCatalog *primary,
    const I18nCatalog *secondary);

#endif
