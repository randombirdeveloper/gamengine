#ifndef TEST_FPS_GPU_FIXTURE_H
#define TEST_FPS_GPU_FIXTURE_H

#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "core/core_defs.h"
#include "vfs/vfs_context.h"

typedef struct TestFpsGpuFixture {
    MockRhiDevice backend;
    RhiDevice device;
    VfsContext vfs;
} TestFpsGpuFixture;

EngineResult test_fps_gpu_fixture_init(TestFpsGpuFixture *fixture, Allocator *allocator);
void test_fps_gpu_fixture_cleanup(TestFpsGpuFixture *fixture);

#endif
