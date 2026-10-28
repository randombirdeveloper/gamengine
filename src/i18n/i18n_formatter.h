#ifndef I18N_I18N_FORMATTER_H
#define I18N_I18N_FORMATTER_H

#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"

typedef struct I18nFormatParam {
    StringView name;
    StringView value;
} I18nFormatParam;

ENGINE_NODISCARD EngineResult i18n_formatter_format(
    Allocator *out_allocator,
    StringView template_utf8,
    const I18nFormatParam *params,
    size_t param_count,
    char **out_utf8,
    size_t *out_length_bytes);

ENGINE_NODISCARD EngineResult i18n_formatter_extract_tokens(
    StringView template_utf8,
    StringView *out_tokens,
    size_t max_tokens,
    size_t *out_token_count);

ENGINE_NODISCARD EngineResult i18n_formatter_verify_token_parity(
    StringView primary_template,
    StringView secondary_template);

#endif
