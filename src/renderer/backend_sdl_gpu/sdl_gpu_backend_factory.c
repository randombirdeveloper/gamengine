#include "renderer/backend_sdl_gpu/sdl_gpu_backend_factory.h"
#include <string.h>
#include "renderer/backend_sdl_gpu/sdl_gpu_device.h"

EngineResult sdl_gpu_backend_factory_create(
    Allocator *allocator,
    const PlatformWindow *window,
    const SdlGpuBackendFactoryConfig *config,
    RhiDevice *out_device,
    void **out_backend_state)
{
    if (allocator == NULL || out_device == NULL || out_backend_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuDevice *gpu_dev = NULL;
    EngineResult alloc_res = allocator_alloc_zeroed(
        allocator,
        sizeof(SdlGpuDevice),
        _Alignof(SdlGpuDevice),
        (void **)&gpu_dev);
    if (alloc_res != ENGINE_RESULT_OK) {
        return alloc_res;
    }
    SDL_Window *sdl_win = NULL;
    if (window != NULL) {
        sdl_win = (SDL_Window *)platform_window_native_handle(window);
        if (sdl_win == NULL) {
            engine_result_ignore(allocator_free(allocator, gpu_dev, sizeof(SdlGpuDevice)));
            return ENGINE_RESULT_ERR_PLATFORM_BACKEND_FAILURE;
        }
    }
    SdlGpuDeviceConfig dev_cfg = {0};
    if (config != NULL) {
        dev_cfg.driver_name = config->driver_name;
        dev_cfg.present_mode = config->present_mode;
        dev_cfg.window_width = config->window_width;
        dev_cfg.window_height = config->window_height;
        dev_cfg.debug_mode = config->debug_mode;
    } else {
        dev_cfg.window_width = SDL_GPU_FACTORY_DEFAULT_WIDTH;
        dev_cfg.window_height = SDL_GPU_FACTORY_DEFAULT_HEIGHT;
    }
    EngineResult init_res = sdl_gpu_device_init(gpu_dev, allocator, sdl_win, &dev_cfg);
    if (init_res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, gpu_dev, sizeof(SdlGpuDevice)));
        return init_res;
    }
    sdl_gpu_device_get_rhi_device(gpu_dev, out_device);
    *out_backend_state = gpu_dev;
    return ENGINE_RESULT_OK;
}

EngineResult sdl_gpu_backend_factory_destroy(
    Allocator *allocator,
    void *backend_state)
{
    if (allocator == NULL || backend_state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    SdlGpuDevice *gpu_dev = (SdlGpuDevice *)backend_state;
    EngineResult res = sdl_gpu_device_cleanup(gpu_dev);
    EngineResult free_res = allocator_free(allocator, gpu_dev, sizeof(SdlGpuDevice));
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    return free_res;
}
