#ifndef PLATFORM_BACKEND_MOCK_MOCK_DYNAMIC_LIBRARY_H
#define PLATFORM_BACKEND_MOCK_MOCK_DYNAMIC_LIBRARY_H

#include <stdbool.h>
#include <stdint.h>
#include "platform/dynamic_library.h"

typedef struct MockDynamicLibraryBackend {
    const char *expected_path;
    const char *expected_symbol;
    DynamicLibraryFunction symbol_address;
    EngineResult open_result;
    EngineResult symbol_result;
    uint32_t open_count;
    uint32_t close_count;
    bool loaded;
} MockDynamicLibraryBackend;

ENGINE_NODISCARD EngineResult mock_dynamic_library_init(
    MockDynamicLibraryBackend *backend,
    const char *expected_path,
    const char *expected_symbol,
    DynamicLibraryFunction symbol_address);

void mock_dynamic_library_set_results(
    MockDynamicLibraryBackend *backend,
    EngineResult open_result,
    EngineResult symbol_result);

DynamicLibraryVTable mock_dynamic_library_vtable(void);

#endif
