#ifndef TESTS_CONFIG_TEST_CONFIG_SCHEMA_DEFS_H
#define TESTS_CONFIG_TEST_CONFIG_SCHEMA_DEFS_H

#define TEST_CFG_SCHEMA_SUITE_NAME "config_schema"
#define TEST_CASE_CFG_SCHEMA_VALID_AND_OPTIONAL "validate_required_optional_and_bounds"
#define TEST_CASE_CFG_SCHEMA_VIOLATIONS "missing_required_type_mismatch_and_out_of_range"

#define TEST_CFG_SCHEMA_DOC_VALID \
    "[audio]\n" \
    "sample_rate = 48000\n" \
    "master_gain = 0.85\n" \
    "pos = (0.0, 5.0, -2.0)\n"

#define TEST_CFG_SCHEMA_DOC_OUT_OF_RANGE \
    "[audio]\n" \
    "sample_rate = 48000\n" \
    "master_gain = 1.5\n" \
    "pos = (0.0, 5.0, -2.0)\n"

#define TEST_CFG_SCHEMA_DOC_WRONG_TYPE \
    "[audio]\n" \
    "sample_rate = \"loud\"\n" \
    "master_gain = 0.5\n" \
    "pos = (0.0, 5.0, -2.0)\n"

#define TEST_CFG_SCHEMA_KEY_RATE "audio.sample_rate"
#define TEST_CFG_SCHEMA_KEY_GAIN "audio.master_gain"
#define TEST_CFG_SCHEMA_KEY_POS "audio.pos"
#define TEST_CFG_SCHEMA_KEY_OPT "audio.optional_device"
#define TEST_CFG_SCHEMA_KEY_MISSING_REQ "audio.required_channels"

#define TEST_CFG_SCHEMA_RATE_MIN 8000.0
#define TEST_CFG_SCHEMA_RATE_MAX 192000.0
#define TEST_CFG_SCHEMA_GAIN_MIN 0.0
#define TEST_CFG_SCHEMA_GAIN_MAX 1.0
#define TEST_CFG_SCHEMA_POS_MIN (-100.0)
#define TEST_CFG_SCHEMA_POS_MAX 100.0

#endif
