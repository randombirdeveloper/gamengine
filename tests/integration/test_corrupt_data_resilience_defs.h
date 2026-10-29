#ifndef TESTS_INTEGRATION_TEST_CORRUPT_DATA_RESILIENCE_DEFS_H
#define TESTS_INTEGRATION_TEST_CORRUPT_DATA_RESILIENCE_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define TEST_SUITE_CORRUPT_RESILIENCE "integration.corrupt_data_resilience"
#define TEST_CASE_CORRUPT_CONFIG "test_corrupt_config_resilience"
#define TEST_CASE_CORRUPT_VFS "test_corrupt_vfs_archive_resilience"
#define TEST_CASE_CORRUPT_UTF8 "test_corrupt_utf8_resilience"
#define TEST_CASE_CORRUPT_SCENE "test_corrupt_scene_resilience"
#define TEST_CASE_CORRUPT_ASSETS "test_corrupt_assets_resilience"

#define TEST_CORRUPT_U32_ZERO 0U
#define TEST_CORRUPT_U32_ONE 1U
#define TEST_CORRUPT_GARBAGE_SIZE 128U
#define TEST_CORRUPT_GARBAGE_BYTE 0x7FU

#define TEST_CORRUPT_CFG_UNCLOSED "[unclosed_section\nkey = 1"
#define TEST_CORRUPT_CFG_UNTERMINATED "key = \"unterminated string"
#define TEST_CORRUPT_CFG_BAD_TOKEN "key = @#$%"

#define TEST_CORRUPT_UTF8_OVERLONG "\xC0\xAF"
#define TEST_CORRUPT_UTF8_TRUNCATED "\xE2\x82"
#define TEST_CORRUPT_UTF8_STRAY_CONT "\x80"
#define TEST_CORRUPT_UTF8_INVALID_LEAD "\xF5"

#define TEST_CORRUPT_MAGIC_BAD "BADMAGIC"
#define TEST_CORRUPT_WAV_HEADER "NOPE\x00\x00\x00\x00WAVE"
#define TEST_CORRUPT_ATLAS_TEXT "{\"frames\":[unclosed"

#endif
