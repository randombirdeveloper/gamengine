#include "i18n/i18n_plural.h"
#include "core/core_defs.h"
#include "i18n/i18n_defs.h"

static uint64_t abs_int64_to_u64(int64_t value)
{
    if (value < I18N_PLURAL_COUNT_ZERO) {
        return (~(uint64_t)value) + U64_ONE;
    }
    return (uint64_t)value;
}

EngineResult i18n_plural_parse_rule(StringView rule_name, I18nPluralRule *out_rule)
{
    if (out_rule == NULL || string_view_is_empty(rule_name)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (string_view_equals_cstr(rule_name, I18N_PLURAL_NAME_ONE_OTHER)) {
        *out_rule = I18N_PLURAL_RULE_ONE_OTHER;
        return ENGINE_RESULT_OK;
    }
    if (string_view_equals_cstr(rule_name, I18N_PLURAL_NAME_TURKISH)) {
        *out_rule = I18N_PLURAL_RULE_TURKISH_ONE_OTHER;
        return ENGINE_RESULT_OK;
    }
    if (string_view_equals_cstr(rule_name, I18N_PLURAL_NAME_SLAVIC)) {
        *out_rule = I18N_PLURAL_RULE_SLAVIC;
        return ENGINE_RESULT_OK;
    }
    if (string_view_equals_cstr(rule_name, I18N_PLURAL_NAME_ARABIC)) {
        *out_rule = I18N_PLURAL_RULE_ARABIC;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
}

I18nPluralCategory i18n_plural_select(I18nPluralRule rule, int64_t count)
{
    uint64_t abs_n = abs_int64_to_u64(count);
    int64_t mod10 = (int64_t)(abs_n % (uint64_t)I18N_PLURAL_MOD_10);
    int64_t mod100 = (int64_t)(abs_n % (uint64_t)I18N_PLURAL_MOD_100);

    switch (rule) {
        case I18N_PLURAL_RULE_ONE_OTHER:
        case I18N_PLURAL_RULE_TURKISH_ONE_OTHER:
            return (abs_n == (uint64_t)I18N_PLURAL_COUNT_ONE)
                       ? I18N_PLURAL_CATEGORY_ONE
                       : I18N_PLURAL_CATEGORY_OTHER;

        case I18N_PLURAL_RULE_SLAVIC:
            if (mod10 == I18N_PLURAL_COUNT_ONE && mod100 != I18N_PLURAL_SLAVIC_TEEN_MIN) {
                return I18N_PLURAL_CATEGORY_ONE;
            }
            if (mod10 >= I18N_PLURAL_SLAVIC_FEW_MIN && mod10 <= I18N_PLURAL_SLAVIC_FEW_MAX &&
                (mod100 < I18N_PLURAL_SLAVIC_TEEN_MIN || mod100 > I18N_PLURAL_SLAVIC_TEEN_MAX)) {
                return I18N_PLURAL_CATEGORY_FEW;
            }
            return I18N_PLURAL_CATEGORY_MANY;

        case I18N_PLURAL_RULE_ARABIC:
            if (abs_n == (uint64_t)I18N_PLURAL_COUNT_ZERO) {
                return I18N_PLURAL_CATEGORY_ZERO;
            }
            if (abs_n == (uint64_t)I18N_PLURAL_COUNT_ONE) {
                return I18N_PLURAL_CATEGORY_ONE;
            }
            if (abs_n == (uint64_t)I18N_PLURAL_COUNT_TWO ||
                (mod100 >= I18N_PLURAL_ARABIC_FEW_MIN && mod100 <= I18N_PLURAL_ARABIC_FEW_MAX)) {
                return I18N_PLURAL_CATEGORY_FEW;
            }
            if (mod100 >= I18N_PLURAL_ARABIC_MANY_MIN && mod100 <= I18N_PLURAL_ARABIC_MANY_MAX) {
                return I18N_PLURAL_CATEGORY_MANY;
            }
            return I18N_PLURAL_CATEGORY_OTHER;

        default:
            return I18N_PLURAL_CATEGORY_OTHER;
    }
}

StringView i18n_plural_category_suffix(I18nPluralCategory category)
{
    switch (category) {
        case I18N_PLURAL_CATEGORY_ZERO:
            return string_view_from_cstr(I18N_PLURAL_SUFFIX_ZERO);
        case I18N_PLURAL_CATEGORY_ONE:
            return string_view_from_cstr(I18N_PLURAL_SUFFIX_ONE);
        case I18N_PLURAL_CATEGORY_FEW:
            return string_view_from_cstr(I18N_PLURAL_SUFFIX_FEW);
        case I18N_PLURAL_CATEGORY_MANY:
            return string_view_from_cstr(I18N_PLURAL_SUFFIX_MANY);
        case I18N_PLURAL_CATEGORY_OTHER:
        default:
            return string_view_from_cstr(I18N_PLURAL_SUFFIX_OTHER);
    }
}
