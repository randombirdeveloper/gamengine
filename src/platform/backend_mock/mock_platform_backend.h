#ifndef PLATFORM_BACKEND_MOCK_MOCK_PLATFORM_BACKEND_H
#define PLATFORM_BACKEND_MOCK_MOCK_PLATFORM_BACKEND_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"

typedef struct MockPlatformBackend MockPlatformBackend;

ENGINE_NODISCARD EngineResult mock_platform_backend_create(
    Allocator *allocator,
    MockPlatformBackend **out_backend);

ENGINE_NODISCARD EngineResult mock_platform_backend_destroy(
    MockPlatformBackend *backend);

PlatformBackendVTable mock_platform_backend_vtable(void);

ENGINE_NODISCARD EngineResult mock_platform_backend_push_event(
    MockPlatformBackend *backend,
    const PlatformEvent *event);

void mock_platform_backend_set_dpi(
    MockPlatformBackend *backend,
    float dpi_scale);

void mock_platform_backend_set_window_size(
    MockPlatformBackend *backend,
    uint32_t width,
    uint32_t height);

bool mock_platform_backend_is_window_created(
    const MockPlatformBackend *backend);

const char *mock_platform_backend_window_title(
    const MockPlatformBackend *backend);

void mock_platform_backend_set_counter(
    MockPlatformBackend *backend,
    uint64_t counter);

void mock_platform_backend_advance_counter(
    MockPlatformBackend *backend,
    uint64_t delta_ticks);

void mock_platform_backend_set_frequency(
    MockPlatformBackend *backend,
    uint64_t frequency);

uint32_t mock_platform_backend_last_delay_ms(
    const MockPlatformBackend *backend);

#endif
