#ifndef TESTS_I18N_TEST_I18N_UTF8_DEFS_H
#define TESTS_I18N_TEST_I18N_UTF8_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_UTF8_SUITE_NAME "i18n_utf8"
#define TEST_CASE_UTF8_DECODE_ENCODE_AND_TURKISH_CASE "decode_encode_count_and_turkish_case"
#define TEST_CASE_UTF8_REJECT_OVERLONG_SURROGATE_AND_OOM "reject_overlong_surrogate_truncated_and_oom"

#define TEST_UTF8_TURKISH_ALPHABET "ĞğÜüŞşİıÖöÇç"
#define TEST_UTF8_TURKISH_CP_COUNT ((size_t)12U)

#define TEST_UTF8_TR_LOWER_PHRASE "ışık ve iğne"
#define TEST_UTF8_TR_UPPER_PHRASE "IŞIK VE İĞNE"
#define TEST_UTF8_EN_LOWER "input"
#define TEST_UTF8_EN_UPPER "INPUT"

#define TEST_UTF8_CP_GAMEPAD ((uint32_t)0x1F3AEU)
#define TEST_UTF8_CP_EURO ((uint32_t)0x20ACU)
#define TEST_UTF8_CP_SURROGATE ((uint32_t)0xD800U)
#define TEST_UTF8_CP_TOO_HIGH ((uint32_t)0x110000U)
#define TEST_UTF8_ENC_BUF_BYTES ((size_t)8U)
#define TEST_UTF8_LEN_EURO ((size_t)3U)
#define TEST_UTF8_LEN_GAMEPAD ((size_t)4U)

#define TEST_UTF8_BAD_OVERLONG_0 ((uint8_t)0xC0U)
#define TEST_UTF8_BAD_OVERLONG_1 ((uint8_t)0xAFU)
#define TEST_UTF8_BAD_SURR_0 ((uint8_t)0xEDU)
#define TEST_UTF8_BAD_SURR_1 ((uint8_t)0xA0U)
#define TEST_UTF8_BAD_SURR_2 ((uint8_t)0x80U)
#define TEST_UTF8_BAD_HIGH_0 ((uint8_t)0xF5U)
#define TEST_UTF8_BAD_CONT ((uint8_t)0x80U)
#define TEST_UTF8_BAD_TRUNC_0 ((uint8_t)0xE2U)
#define TEST_UTF8_BAD_TRUNC_1 ((uint8_t)0x82U)

#endif
