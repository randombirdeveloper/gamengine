#ifndef TESTS_I18N_TEST_I18N_CONTEXT_DEFS_H
#define TESTS_I18N_TEST_I18N_CONTEXT_DEFS_H

#include <stdint.h>

#define TEST_I18N_CTX_SUITE_NAME "i18n_context"
#define TEST_CASE_I18N_CTX_SWITCH_FALLBACK_AND_PLURAL "hot_switch_fallback_chain_and_plural_format"
#define TEST_CASE_I18N_CTX_MISSING_LOCALE_AND_OOM "missing_locale_missing_key_and_oom"

#define TEST_I18N_CTX_SCHEME "locales"
#define TEST_I18N_CTX_MAN_FILE "locale_manifest.cfg"
#define TEST_I18N_CTX_MAN_URI "@locales://locale_manifest.cfg"
#define TEST_I18N_CTX_EN_FILE "en-US.loc"
#define TEST_I18N_CTX_TR_FILE "tr-TR.loc"
#define TEST_I18N_CTX_TAG_EN "en-US"
#define TEST_I18N_CTX_TAG_TR "tr-TR"
#define TEST_I18N_CTX_TAG_BAD "de-DE"

#define TEST_I18N_CTX_MANIFEST \
    "[locales.registry]\n" \
    "supported_tags = [\"en-US\", \"tr-TR\"]\n" \
    "primary_fallback_tag = \"en-US\"\n" \
    "[locale.en_US]\n" \
    "tag = \"en-US\"\n" \
    "display_name_native = \"English\"\n" \
    "catalog_uri = \"@locales://en-US.loc\"\n" \
    "plural_rule = \"one_other\"\n" \
    "text_direction = \"ltr\"\n" \
    "primary_font_asset = \"ui.font.sdf\"\n" \
    "unicode_ranges = [32, 126]\n" \
    "[locale.tr_TR]\n" \
    "tag = \"tr-TR\"\n" \
    "display_name_native = \"Türkçe\"\n" \
    "catalog_uri = \"@locales://tr-TR.loc\"\n" \
    "plural_rule = \"turkish_one_other\"\n" \
    "text_direction = \"ltr\"\n" \
    "uppercase_dotted_i_mode = true\n" \
    "primary_font_asset = \"ui.font.sdf\"\n" \
    "unicode_ranges = [32, 126, 304, 305]\n"

#define TEST_I18N_CTX_EN_LOC \
    "[ui]\n" \
    "only_en = \"Fallback Text\"\n" \
    "coins.zero = \"No coins\"\n" \
    "coins.one = \"{count} coin\"\n" \
    "coins.other = \"{count} coins\"\n"

#define TEST_I18N_CTX_TR_LOC \
    "[ui]\n" \
    "coins.zero = \"Hiç altın yok\"\n" \
    "coins.one = \"{count} altın\"\n" \
    "coins.other = \"{count} altın\"\n"

#define TEST_I18N_CTX_KEY_ONLY_EN "ui.only_en"
#define TEST_I18N_CTX_KEY_COINS "ui.coins"
#define TEST_I18N_CTX_KEY_ABSENT "ui.absent"
#define TEST_I18N_CTX_EXP_FALLBACK "Fallback Text"
#define TEST_I18N_CTX_EXP_TR_ZERO "Hiç altın yok"
#define TEST_I18N_CTX_EXP_EN_FIVE "5 coins"
#define TEST_I18N_CTX_CNT_ZERO ((int64_t)0LL)
#define TEST_I18N_CTX_CNT_FIVE ((int64_t)5LL)
#define TEST_I18N_CTX_PRIO ((int32_t)10)
#define TEST_I18N_CTX_TICKS ((uint64_t)10ULL)
#define TEST_I18N_CTX_OOM_CAP ((uint64_t)128ULL)

#define TEST_I18N_CTX_EXTRA_CASE "supplemental_catalog_load_fallback_and_oom"
#define TEST_I18N_CTX_EXTRA_FILE "frontend.loc"
#define TEST_I18N_CTX_EXTRA_FIELDS "\n[locale.en_US]\nsupplemental_catalog_uri = \"@locales://frontend.loc\"\n"
#define TEST_I18N_CTX_EXTRA_CONTENT "[ui]\nextra = \"ADDITIONAL\"\n"
#define TEST_I18N_CTX_EXTRA_KEY "ui.extra"
#define TEST_I18N_CTX_EXTRA_VALUE "ADDITIONAL"
#endif
