#ifndef I18N_I18N_PLURAL_H
#define I18N_I18N_PLURAL_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"

typedef enum I18nPluralRule {
    I18N_PLURAL_RULE_ONE_OTHER = 1,
    I18N_PLURAL_RULE_TURKISH_ONE_OTHER = 2,
    I18N_PLURAL_RULE_SLAVIC = 3,
    I18N_PLURAL_RULE_ARABIC = 4
} I18nPluralRule;

typedef enum I18nPluralCategory {
    I18N_PLURAL_CATEGORY_ZERO = 0,
    I18N_PLURAL_CATEGORY_ONE = 1,
    I18N_PLURAL_CATEGORY_FEW = 2,
    I18N_PLURAL_CATEGORY_MANY = 3,
    I18N_PLURAL_CATEGORY_OTHER = 4
} I18nPluralCategory;

ENGINE_NODISCARD EngineResult i18n_plural_parse_rule(
    StringView rule_name,
    I18nPluralRule *out_rule);

I18nPluralCategory i18n_plural_select(
    I18nPluralRule rule,
    int64_t count);

StringView i18n_plural_category_suffix(I18nPluralCategory category);

#endif
