#ifndef PLATFORM_BACKEND_MOCK_TEST_MOCK_PLATFORM_BACKEND_DEFS_H
#define PLATFORM_BACKEND_MOCK_TEST_MOCK_PLATFORM_BACKEND_DEFS_H

#include <stdint.h>

#define TEST_MOCK_PLATFORM_SUITE_NAME "platform.mock_platform_backend"
#define TEST_CASE_MOCK_PLAT_LIFECYCLE "mock_platform_lifecycle"
#define TEST_CASE_MOCK_PLAT_DPI "mock_platform_dpi_size"
#define TEST_CASE_MOCK_PLAT_BOUNDS "mock_platform_invalid_and_oom"

#define TEST_MOCK_PLAT_CUSTOM_WIDTH ((uint32_t)1920U)
#define TEST_MOCK_PLAT_CUSTOM_HEIGHT ((uint32_t)1080U)
#define TEST_MOCK_PLAT_CUSTOM_DPI (2.0f)
#define TEST_MOCK_PLAT_INVALID_DPI (-1.0f)
#define TEST_MOCK_PLAT_FLOAT_EPS (0.001f)

#endif
