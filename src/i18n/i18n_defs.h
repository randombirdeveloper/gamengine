#ifndef I18N_I18N_DEFS_H
#define I18N_I18N_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define I18N_UTF8_ASCII_MAX_BYTE ((uint8_t)0x7FU)
#define I18N_UTF8_CONT_MASK ((uint8_t)0xC0U)
#define I18N_UTF8_CONT_TAG ((uint8_t)0x80U)
#define I18N_UTF8_CONT_PAYLOAD_MASK ((uint8_t)0x3FU)

#define I18N_UTF8_LEAD2_MIN ((uint8_t)0xC2U)
#define I18N_UTF8_LEAD2_MAX ((uint8_t)0xDFU)
#define I18N_UTF8_LEAD2_PAYLOAD_MASK ((uint8_t)0x1FU)

#define I18N_UTF8_LEAD3_MIN ((uint8_t)0xE0U)
#define I18N_UTF8_LEAD3_OVERLONG_BYTE ((uint8_t)0xE0U)
#define I18N_UTF8_LEAD3_OVERLONG_MIN_B1 ((uint8_t)0xA0U)
#define I18N_UTF8_LEAD3_SURROGATE_BYTE ((uint8_t)0xEDU)
#define I18N_UTF8_LEAD3_SURROGATE_MIN_B1 ((uint8_t)0xA0U)
#define I18N_UTF8_LEAD3_MAX ((uint8_t)0xEFU)
#define I18N_UTF8_LEAD3_PAYLOAD_MASK ((uint8_t)0x0FU)

#define I18N_UTF8_LEAD4_MIN ((uint8_t)0xF0U)
#define I18N_UTF8_LEAD4_OVERLONG_BYTE ((uint8_t)0xF0U)
#define I18N_UTF8_LEAD4_OVERLONG_MIN_B1 ((uint8_t)0x90U)
#define I18N_UTF8_LEAD4_MAX ((uint8_t)0xF4U)
#define I18N_UTF8_LEAD4_MAX_B1 ((uint8_t)0x8FU)
#define I18N_UTF8_LEAD4_PAYLOAD_MASK ((uint8_t)0x07U)

#define I18N_UTF8_ENC2_PREFIX ((uint8_t)0xC0U)
#define I18N_UTF8_ENC3_PREFIX ((uint8_t)0xE0U)
#define I18N_UTF8_ENC4_PREFIX ((uint8_t)0xF0U)

#define I18N_UTF8_SHIFT_6 6U
#define I18N_UTF8_SHIFT_12 12U
#define I18N_UTF8_SHIFT_18 18U

#define I18N_UTF8_LEN_1 ((size_t)1U)
#define I18N_UTF8_LEN_2 ((size_t)2U)
#define I18N_UTF8_LEN_3 ((size_t)3U)
#define I18N_UTF8_LEN_4 ((size_t)4U)
#define I18N_UTF8_MAX_SEQ_BYTES ((size_t)4U)

#define I18N_UNICODE_MAX_ASCII ((uint32_t)0x007FU)
#define I18N_UNICODE_MAX_2BYTE ((uint32_t)0x07FFU)
#define I18N_UNICODE_MAX_3BYTE ((uint32_t)0xFFFFU)
#define I18N_UNICODE_MAX_VALID ((uint32_t)0x10FFFFU)
#define I18N_UNICODE_SURROGATE_MIN ((uint32_t)0xD800U)
#define I18N_UNICODE_SURROGATE_MAX ((uint32_t)0xDFFFU)

#define I18N_CP_UPPER_A ((uint32_t)0x0041U)
#define I18N_CP_UPPER_Z ((uint32_t)0x005AU)
#define I18N_CP_LOWER_A ((uint32_t)0x0061U)
#define I18N_CP_LOWER_Z ((uint32_t)0x007AU)
#define I18N_CP_ASCII_CASE_DELTA ((uint32_t)0x0020U)
#define I18N_CP_UPPER_I ((uint32_t)0x0049U)
#define I18N_CP_LOWER_I ((uint32_t)0x0069U)
#define I18N_CP_TURKISH_UPPER_DOTTED_I ((uint32_t)0x0130U)
#define I18N_CP_TURKISH_LOWER_DOTLESS_I ((uint32_t)0x0131U)
#define I18N_CP_TURKISH_UPPER_G_BREVE ((uint32_t)0x011EU)
#define I18N_CP_TURKISH_LOWER_G_BREVE ((uint32_t)0x011FU)
#define I18N_CP_TURKISH_UPPER_S_CEDILLA ((uint32_t)0x015EU)
#define I18N_CP_TURKISH_LOWER_S_CEDILLA ((uint32_t)0x015FU)
#define I18N_CP_LATIN1_UPPER_1_MIN ((uint32_t)0x00C0U)
#define I18N_CP_LATIN1_UPPER_1_MAX ((uint32_t)0x00D6U)
#define I18N_CP_LATIN1_UPPER_2_MIN ((uint32_t)0x00D8U)
#define I18N_CP_LATIN1_UPPER_2_MAX ((uint32_t)0x00DEU)
#define I18N_CP_LATIN1_LOWER_1_MIN ((uint32_t)0x00E0U)
#define I18N_CP_LATIN1_LOWER_1_MAX ((uint32_t)0x00F6U)
#define I18N_CP_LATIN1_LOWER_2_MIN ((uint32_t)0x00F8U)
#define I18N_CP_LATIN1_LOWER_2_MAX ((uint32_t)0x00FEU)

#define I18N_PLURAL_NAME_ONE_OTHER "one_other"
#define I18N_PLURAL_NAME_TURKISH "turkish_one_other"
#define I18N_PLURAL_NAME_SLAVIC "slavic"
#define I18N_PLURAL_NAME_ARABIC "arabic"

#define I18N_PLURAL_SUFFIX_ZERO ".zero"
#define I18N_PLURAL_SUFFIX_ONE ".one"
#define I18N_PLURAL_SUFFIX_FEW ".few"
#define I18N_PLURAL_SUFFIX_MANY ".many"
#define I18N_PLURAL_SUFFIX_OTHER ".other"

#define I18N_PLURAL_COUNT_ZERO ((int64_t)0LL)
#define I18N_PLURAL_COUNT_ONE ((int64_t)1LL)
#define I18N_PLURAL_COUNT_TWO ((int64_t)2LL)
#define I18N_PLURAL_MOD_10 ((int64_t)10LL)
#define I18N_PLURAL_MOD_100 ((int64_t)100LL)
#define I18N_PLURAL_SLAVIC_FEW_MIN ((int64_t)2LL)
#define I18N_PLURAL_SLAVIC_FEW_MAX ((int64_t)4LL)
#define I18N_PLURAL_SLAVIC_TEEN_MIN ((int64_t)11LL)
#define I18N_PLURAL_SLAVIC_TEEN_MAX ((int64_t)14LL)
#define I18N_PLURAL_ARABIC_FEW_MIN ((int64_t)3LL)
#define I18N_PLURAL_ARABIC_FEW_MAX ((int64_t)10LL)
#define I18N_PLURAL_ARABIC_MANY_MIN ((int64_t)11LL)
#define I18N_PLURAL_ARABIC_MANY_MAX ((int64_t)99LL)

#define I18N_FMT_CHAR_OPEN_BRACE '{'
#define I18N_FMT_CHAR_CLOSE_BRACE '}'
#define I18N_FMT_MAX_TOKENS ((size_t)32U)
#define I18N_FMT_MAX_KEY_PATH_BYTES ((size_t)256U)
#define I18N_FMT_INT64_BUF_BYTES ((size_t)32U)
#define I18N_FMT_DECIMAL_BASE ((uint64_t)10ULL)
#define I18N_FMT_CHAR_MINUS '-'
#define I18N_FMT_CHAR_ZERO '0'
#define I18N_FMT_CHAR_UNDERSCORE '_'
#define I18N_FMT_CHAR_LOWER_A 'a'
#define I18N_FMT_CHAR_LOWER_Z 'z'
#define I18N_FMT_CHAR_UPPER_A 'A'
#define I18N_FMT_CHAR_UPPER_Z 'Z'
#define I18N_FMT_CHAR_DIGIT_9 '9'
#define I18N_FMT_PARAM_COUNT "count"
#define I18N_FMT_STEP_ESCAPED_BRACE ((size_t)2U)

#define I18N_CATALOG_INITIAL_CAPACITY ((size_t)64U)
#define I18N_CATALOG_ARENA_PAGE_BYTES ((size_t)4096U)
#define I18N_CATALOG_NO_CHAIN_INDEX ((size_t)SIZE_MAX)
#define I18N_CHAR_DOT '.'
#define I18N_CHAR_HYPHEN '-'
#define I18N_CHAR_UNDERSCORE '_'

#define I18N_MAX_LOCALES ((size_t)16U)
#define I18N_MAX_TAG_BYTES ((size_t)32U)
#define I18N_MAX_DISPLAY_NAME_BYTES ((size_t)64U)
#define I18N_MAX_FONT_KEY_BYTES ((size_t)64U)
#define I18N_MAX_UNICODE_RANGE_VALUES ((size_t)64U)

#define I18N_MANIFEST_KEY_SUPPORTED_TAGS "locales.registry.supported_tags"
#define I18N_MANIFEST_KEY_PRIMARY_FALLBACK "locales.registry.primary_fallback_tag"
#define I18N_MANIFEST_SECTION_PREFIX "locale."
#define I18N_MANIFEST_FIELD_TAG ".tag"
#define I18N_MANIFEST_FIELD_DISPLAY_NAME ".display_name_native"
#define I18N_MANIFEST_FIELD_SUPPLEMENTAL_URI ".supplemental_catalog_uri"
#define I18N_MANIFEST_FIELD_CATALOG_URI ".catalog_uri"
#define I18N_MANIFEST_FIELD_PLURAL_RULE ".plural_rule"
#define I18N_MANIFEST_FIELD_TEXT_DIR ".text_direction"
#define I18N_MANIFEST_FIELD_DOTTED_I ".uppercase_dotted_i_mode"
#define I18N_MANIFEST_FIELD_FONT_ASSET ".primary_font_asset"
#define I18N_MANIFEST_FIELD_UNICODE_RANGES ".unicode_ranges"
#define I18N_TEXT_DIR_LTR "ltr"
#define I18N_TEXT_DIR_RTL "rtl"
#define I18N_UNICODE_RANGE_PAIR_STRIDE ((size_t)2U)

#define I18N_MISSING_KEY_FALLBACK "[[missing_locale_key]]"

#endif
