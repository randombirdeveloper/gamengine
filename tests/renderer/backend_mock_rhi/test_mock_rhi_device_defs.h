#ifndef TESTS_RENDERER_BACKEND_MOCK_RHI_TEST_MOCK_RHI_DEVICE_DEFS_H
#define TESTS_RENDERER_BACKEND_MOCK_RHI_TEST_MOCK_RHI_DEVICE_DEFS_H

#include <stdint.h>

#define TEST_MOCK_DEV_BUF_SIZE (512U)
#define TEST_MOCK_DEV_TEX_SIZE (128U)
#define TEST_MOCK_DEV_SLOT_ZERO (0U)
#define TEST_MOCK_DEV_OFFSET_ZERO (0U)
#define TEST_MOCK_DEV_GEN_VALID (1U)

#define TEST_MOCK_DEVICE_SUITE_NAME "mock_rhi_device"
#define TEST_MOCK_DEVICE_CASE_LIFECYCLE "mock_rhi_device_lifecycle_and_dispatch"
#define TEST_MOCK_DEVICE_CASE_LEAK "mock_rhi_device_leak_detection"
#define TEST_MOCK_DEVICE_CASE_FAILURE "mock_rhi_device_failure_injection"
#define TEST_MOCK_DEVICE_CASE_FRAME_LIFECYCLE "mock_rhi_device_frame_lifecycle"

#endif
