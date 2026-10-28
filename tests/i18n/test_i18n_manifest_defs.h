#ifndef TESTS_I18N_TEST_I18N_MANIFEST_DEFS_H
#define TESTS_I18N_TEST_I18N_MANIFEST_DEFS_H

#include <stdint.h>

#define TEST_MAN_SUITE_NAME "i18n_manifest"
#define TEST_CASE_MAN_PARSE_NOMINAL "parse_manifest_descriptors_and_ranges"
#define TEST_CASE_MAN_INVALID_SCHEMA_AND_OOM "invalid_manifest_schema_and_oom"

#define TEST_MAN_SCHEME "locales"
#define TEST_MAN_FILE "locale_manifest.cfg"
#define TEST_MAN_URI "@locales://locale_manifest.cfg"
#define TEST_MAN_BAD_FILE "bad_manifest.cfg"
#define TEST_MAN_BAD_URI "@locales://bad_manifest.cfg"
#define TEST_MAN_TAG_TR "tr-TR"
#define TEST_MAN_TAG_MISSING "fr-FR"
#define TEST_MAN_PRIO ((int32_t)10)
#define TEST_MAN_TICKS ((uint64_t)10ULL)

#define TEST_MAN_VALID_DOC \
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

#define TEST_MAN_BAD_DOC \
    "[locales.registry]\n" \
    "supported_tags = [\"en-US\"]\n" \
    "primary_fallback_tag = \"tr-TR\"\n"

#endif
