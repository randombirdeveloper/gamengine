#ifndef TESTS_I18N_TEST_I18N_CATALOG_DEFS_H
#define TESTS_I18N_TEST_I18N_CATALOG_DEFS_H

#define TEST_CAT_SUITE_NAME "i18n_catalog"
#define TEST_CASE_CAT_LOAD_LOOKUP_AND_PARITY "parse_lookup_by_id_and_verify_parity"
#define TEST_CASE_CAT_PARITY_FAILURE_SYNTAX_AND_OOM "parity_mismatch_non_string_and_oom"

#define TEST_CAT_LOC_EN \
    "[ui.menu]\n" \
    "start = \"Start Game\"\n" \
    "prompt = \"Press [{key}] for {target}\"\n"

#define TEST_CAT_LOC_TR \
    "[ui.menu]\n" \
    "start = \"Oyunu Başlat\"\n" \
    "prompt = \"{target} için [{key}] tuşuna basın\"\n"

#define TEST_CAT_LOC_BAD_TOKEN \
    "[ui.menu]\n" \
    "start = \"Oyunu Başlat\"\n" \
    "prompt = \"{wrong_token} için basın\"\n"

#define TEST_CAT_LOC_NON_STRING "[ui.menu]\nstart = 123\n"
#define TEST_CAT_KEY_START "ui.menu.start"
#define TEST_CAT_EXP_TR_START "Oyunu Başlat"

#endif
